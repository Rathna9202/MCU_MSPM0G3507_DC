/*
 * ControlPilot.cpp
 *
 *  Created on: 15.10.2021
 *      Author: cornelius
 *
 */
#include "../EVTasks/MainTask.h"

// #include "baremetal_errno_stub.h"  // MUST be first

#include <vector>
#include <functional>
#include <iostream>

#include "ControlPilot.h"
#include "Sensor.h"
#include "Rcd.h"
#include "Adc.h"
#include <math.h>
#include <string.h>
#include "DataTypes.h"

// #include "EVConfig.h"

#include "RemoteControlRX.h"
#include "Task.h"

#include "MgmtLink.h"
#include <ti/driverlib/dl_wwdt.h>

#define CP_DBG(fmt, ...) \
    do { MgmtLink* _ml = MgmtLink::getInstance(); \
         if (_ml) _ml->uart_debug_send(fmt, ##__VA_ARGS__); } while (0)

static bool compare_error_flags(const ErrorFlags &a, const ErrorFlags &b) {
	return a.diode_fault == b.diode_fault
			and a.rcd_selftest_failed == b.rcd_selftest_failed
			and a.rcd_triggered == b.rcd_triggered
			and a.ventilation_not_available == b.ventilation_not_available
			and a.connector_lock_failed == b.connector_lock_failed
			and a.cp_signal_fault == b.cp_signal_fault;
}

ControlPilot::ControlPilot(ControlPilot_HAL &control_pilot_hal,
                           RemoteControlTX &remote_tx,
                           PowerSwitch &power_switch,
                        //    ADE7978 &power_meter,
                           int _connector_id)
    : Task("ControlPilot", STACK_BYTES(1536), 3),  /* Increased from 1024 to 2048 for sensor debug logging */
      connector_id(_connector_id),
      control_pilot_hal(control_pilot_hal),
      remote_tx(remote_tx),
      power_switch(power_switch)
    //   power_meter(power_meter)
{
	/* CRITICAL: Create mutex FIRST before any operations that might fail */
	state_mutex = xSemaphoreCreateMutex();
	if (state_mutex == NULL) {
		// printf("[C%d] FATAL: Failed to create state_mutex - halting\n", connector_id);
		/* Blink LED rapidly and feed watchdog to prevent reset loop */
		while (1) {
			DL_GPIO_setPins(GPIO_GRP_0_GPIO1_PORT, GPIO_GRP_0_GPIO1_PIN);
			for(volatile int i=0; i<100000; i++);
			DL_GPIO_clearPins(GPIO_GRP_0_GPIO1_PORT, GPIO_GRP_0_GPIO1_PIN);
			for(volatile int i=0; i<100000; i++);
			DL_WWDT_restart(WWDT0);
		}
	}
	
	/* Store task handle for direct notifications from RemoteControlRX */
	taskHandle = xTaskGetCurrentTaskHandle();
	
	enable();
	pwm_F();
}

ControlPilot::~ControlPilot() {
	pwm_F();
}

// ---------------------------------------------------------------------------
//  Main loop
/* Global PT1000 pointer — set in StartMainTask, used by C1 CP loop only */
extern Sensor *g_Sensor;
/* Global ADC instance — declared in Adc.cpp */
extern Adc adc;

// ---------------------------------------------------------------------------
void ControlPilot::main() {
	enable();
	int cnt = 0;
	
	/* CRITICAL FIX: Store task handle AFTER task creation completes.
	 * xTaskGetCurrentTaskHandle() only returns valid handle when called
	 * from within the task's execution context (here in main()), NOT
	 * from the constructor which runs in the creating task's context. */
	taskHandle = xTaskGetCurrentTaskHandle();
	
	//printf("MainStart\n");
	while (true) {
		// if (cnt <= 2) {  /* First 3 iterations detailed flow */
		// 	printf("[C%d] CP::main loop START cnt=%d\n", connector_id, cnt);
		// }
		//printf("[C%d] While start cnt=%d\n", connector_id, cnt);
		
		/* Periodic heartbeat to detect silent hangs */
		// if (cnt % 20 == 0) {  /* Every 10 seconds (20 * 500ms) */
		// 	printf("[C%d] Heartbeat: loop=%d heap=%u mutex=%p\n",
		// 	       connector_id, cnt, (unsigned int)xPortGetFreeHeapSize(),
		// 	       (void*)state_mutex);
		// }
		
		// Heartbeat / telemetry (every 4th tick)
		if (cnt++ % 4 == 0) {
			Telemetry t;
			t.cp_voltage_hi = cp_hi;
			t.cp_voltage_lo = cp_lo;
		}
		
		// if (cnt <= 2) {
		// 	printf("[C%d] CP::main sending keep_alive\n", connector_id);
		// }
		remote_tx.send_keep_alive();
		// LED blink pattern
		static bool status_led_on = false;
		if (cnt >= 3) {
			if (!status_led_on) {
				DL_GPIO_setPins(GPIO_GRP_0_STATUS_LED_PORT, GPIO_GRP_0_STATUS_LED_PIN);   // drive HIGH
			} else {
				DL_GPIO_clearPins(GPIO_GRP_0_STATUS_LED_PORT, GPIO_GRP_0_STATUS_LED_PIN); // drive LOW
			}
			status_led_on = !status_led_on;
		}
		/* ── Critical section: state machine + snapshot ───────────────────
		 * run_state_machine() only SETS pending_power_on / pending_power_off
		 * flags — it does NOT call power_on() / power_off() directly.
		 * This keeps all blocking vTaskDelay calls (inside switchOn/switchOff)
		 * out of the mutex window and prevents the deadlock that froze the
		 * firmware during every coil ON/OFF transition. */
		
		/* CRITICAL: Verify mutex is valid before attempting to take it */
		if (state_mutex == NULL) {
			// printf("[C%d] FATAL: state_mutex is NULL - cannot continue\n", connector_id);
			DL_WWDT_restart(WWDT0);
			vTaskDelay(pdMS_TO_TICKS(100));
			continue;
		}
		
		if (xSemaphoreTake(state_mutex, pdMS_TO_TICKS(1000)) == pdFALSE) {
			// /* Mutex acquisition timeout - possible deadlock detected */
			// printf("[C%d] ERROR: state_mutex timeout - potential deadlock\n", connector_id);
			// printf("[C%d] Loop count: %d, Heap free: %u bytes\n", 
			//        connector_id, cnt, (unsigned int)xPortGetFreeHeapSize());
			/* Feed watchdog and continue to next iteration */
			DL_WWDT_restart(WWDT0);
			vTaskDelay(pdMS_TO_TICKS(100));
			continue;
		}
		
		// if (cnt <= 2) {
		// 	printf("[C%d] CP::main taking mutex\n", connector_id);
		// }
		// ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(500));
		// if (cnt <= 2) {
		// 	printf("[C%d] CP::main calling run_state_machine()\n", connector_id);
		// }
		run_state_machine();
		// if (cnt <= 2) {
		// 	printf("[C%d] CP::main run_state_machine() returned, state=%d\n", connector_id, current_state);
		// }
		/* Snapshot everything we need before releasing the mutex */
		CpState    snap_cp_state    = to_CpState(current_state);
		bool       cp_state_changed = (last_state != current_state);
		PpState    snap_pp_state    = current_pp_state;
		bool       pp_state_changed = (last_pp_state != current_pp_state);
		current_relais_state        = power_switch.isOn();
		bool       relais_changed   = (last_relais_state != current_relais_state);
		bool       flags_changed    = !compare_error_flags(last_error_flags, error_flags);
		ErrorFlags snap_error_flags = error_flags;

		/* Capture and clear pending coil action before releasing mutex */
		bool do_power_on    = pending_power_on;
		bool do_power_off   = pending_power_off;
		bool do_three_phase = pending_three_phase;
		bool do_dc_off      = pending_dc_off;
		bool do_pre_off     = pending_pre_off;
		pending_power_on  = false;
		pending_power_off = false;
		pending_dc_off    = false;
		pending_pre_off   = false;  
		/* pending_three_phase is a parameter, leave it set — cleared with pending_power_on */

		/* Update last-sent trackers while still under mutex */
		if (cp_state_changed) last_state       = current_state;
		if (pp_state_changed) last_pp_state     = current_pp_state;
		if (relais_changed)   last_relais_state = current_relais_state;
		if (flags_changed)    last_error_flags  = error_flags;
		
		// if (cnt <= 2) {
		// 	printf("[C%d] CP::main releasing mutex, do_power_on=%d, do_power_off=%d, do_pre_off=%d\n", 
		// 	       connector_id, do_power_on, do_power_off, do_pre_off);
		// }
		xSemaphoreGive(state_mutex);  /* ← RELEASED before any blocking call */
		// vTaskDelay(pdMS_TO_TICKS(500));
		/* ── Coil switching — OUTSIDE the mutex ──────────────────────────
		 * switchOnThreePhase / switchOnSinglePhase / switchOff all contain
		 * critical sections that disable interrupts.
		 * CRITICAL: Must release mutex BEFORE any delays or critical sections! */
		if (do_power_on) {
			// if (cnt <= 5) {
			// 	printf("[C%d] CP::main calling power_on(three_phase=%d)\n", connector_id, do_three_phase);
			// }
			power_on(do_three_phase);
			/* Relay state just changed — update relais snapshot for TX below */
			current_relais_state = power_switch.isOn();
			relais_changed       = (last_relais_state != current_relais_state);
			if (relais_changed) last_relais_state = current_relais_state;
		} else if (do_power_off) {
			if (cnt <= 5) {
				// printf("[C%d] CP::main calling power_off()\n", connector_id);
			}
			power_off();
			// //printf("Power Off\n");
			current_relais_state = power_switch.isOn();
			relais_changed       = (last_relais_state != current_relais_state);
			if (relais_changed) last_relais_state = current_relais_state;
		}
		/* DC coil: forced open whenever CP state is A or B, independent of
		 * whatever Everest last commanded via CoilType_COIL_DC1/DC2. This
		 * runs every scan cycle while in A/B, so it self-heals even if a
		 * stray DC "on" command arrives while the car is unplugged/not-ready. */
		if (do_dc_off) {
			// if (cnt <= 5) {
			// 	printf("[C%d] CP::main calling setDcCoil(false)\n", connector_id);
			// }
			power_switch.setDcCoil(false);
		}
		if (do_pre_off) {                           // NEW
			// if (cnt <= 5) {
			// 	printf("[C%d] CP::main calling setPreCoil(true)\n", connector_id);
			// }
		    power_switch.setPreCoil(true);
		}
		/* ── UART TX — OUTSIDE the mutex ────────────────────────────────── */
		if (cp_state_changed) {
			// if (cnt <= 5) {
			// 	printf("[C%d] CP::main sending CP state=%d\n", connector_id, snap_cp_state);
			// }
			remote_tx.send_cp_state(snap_cp_state, connector_id);
		}
		remote_tx.send_cp_state(snap_cp_state, connector_id);

		if (pp_state_changed) {
			// if (cnt <= 5) {
			// 	printf("[C%d] CP::main sending PP state=%d\n", connector_id, snap_pp_state);
			// }
			remote_tx.send_pp_state(snap_pp_state, connector_id);
		}
		// remote_tx.send_pp_state(snap_pp_state, connector_id);
		
		if (relais_changed) {
			// if (cnt <= 5) {
			// 	printf("[C%d] CP::main sending relay state=%d\n", connector_id, current_relais_state);
			// }
			remote_tx.send_relais_state(current_relais_state, connector_id);
		}

		if (flags_changed) {
			//printf("[C%d] Error flags CHANGED - sending to EVerest\n", connector_id);
			//printf("[C%d] Sending: d=%d rcd_self=%d rcd_trig=%d vent=%d lock=%d cp=%d\n",
			    //    connector_id,
			    //    snap_error_flags.diode_fault,
			    //    snap_error_flags.rcd_selftest_failed,
			    //    snap_error_flags.rcd_triggered,
			    //    snap_error_flags.ventilation_not_available,
			    //    snap_error_flags.connector_lock_failed,
			    //    snap_error_flags.cp_signal_fault);
			remote_tx.send_error_flags(snap_error_flags, connector_id);
			//printf("[C%d] send_error_flags() returned\n", connector_id);
		}
	
		/* Sensor: sample Gun1 PT1000 (N/P taps) + MQ135 smoke + Gun2 PT1000
		 * (N/P taps) every CP cycle. Driven from the connector-1 loop only
		 * so the shared ADC1 5-channel scan runs once per second, not twice;
		 * sendToEverest() sends one message per gun (connector 1 and 2). */
		if (connector_id == 1 && g_Sensor != nullptr) {
			// if (cnt <= 3) {  /* Print first few iterations */
			// 	printf("[C%d] Sensor sampling: g_Sensor=%p\n", connector_id, (void*)g_Sensor);
			// }
			// UART_DBG("Sensor....\n");
			/* Sample sensors - has internal timeout protection */
			g_Sensor->sampleDualSensor();  /* Reads Gun1 N/P + Smoke + Gun2 N/P */
			
			/* Send to EVerest - has validation checks, one message per gun */
			g_Sensor->sendToEverest();     /* Send temperature to EVerest (both guns) */
			
			// if (cnt <= 3) {  /* Print first few iterations */
			// 	printf("[C%d] Sensor sampling complete\n", connector_id);
			// }
			
			/* ── SMOKE DETECTION SAFETY ─────────────────────────────────────
			 * If smoke is detected, immediately switch off the coil for safety.
			 * This is a critical safety feature to prevent fire hazards.
			 * ─────────────────────────────────────────────────────────────── */
			// if (g_Sensor->isSmokeDetected()) {
			// 	//printf("smokedetected\n");
			// 	//printf("[C%d] *** SMOKE DETECTED - EMERGENCY COIL SHUTDOWN ***\r\n", connector_id);
			// 	power_switch.emergencySwitchOff();
				
			// 	/* Set error flag to indicate smoke detection */
			// 	error_flags.ventilation_not_available = true;  /* Reuse existing flag for smoke */
				
			// 	/* Send error notification to EVerest */
			// 	remote_tx.send_error_flags(error_flags, connector_id);
				
			// 	//printf("[C%d] Emergency shutdown complete - coil OFF\r\n", connector_id);
			// }
			//printf("after smoke check\n");
		}
		
		if (cnt <= 2) {
			// printf("[C%d] CP::main loop END, feeding watchdog and delay\n", connector_id);
		}
		//printf("exit1 main\n");
		
		/* Feed watchdog before delay to ensure system doesn't reset during normal operation */
		DL_WWDT_restart(WWDT0);
		
		/* FAST-PATH OPTIMIZATION: Use ulTaskNotifyTake with timeout instead of
		 * vTaskDelay. This allows RemoteControlRX to wake this task immediately
		 * when critical coil commands arrive, achieving <60ms response time
		 * instead of worst-case 100ms polling delay.
		 * 
		 * ulTaskNotifyTake() behavior:
		 *   - Returns immediately if notified (notification count > 0)
		 *   - Otherwise blocks for up to 100ms
		 *   - Clears notification count on return (pdTRUE = clear on exit)
		 * 
		 * This keeps the 100ms periodic cycle for normal operation while
		 * enabling interrupt-speed response (<10ms) for coil commands.
		 */
		ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(100));
		//printf("after vTaskDelay\n");
	}
	//printf("exit2 main\n");
}

// ---------------------------------------------------------------------------
//  State machine
// ---------------------------------------------------------------------------
void ControlPilot::run_state_machine() {
	// static int call_count = 0;
	// if (call_count < 3) {
	// 	printf("[C%d] run_state_machine() ENTRY, call=%d\n", connector_id, call_count);
	// }
	
	// --- Pre-checks (run every cycle) ---
	// ── RCD GPIO polling ──────────────────────────────────────────────────
	// Read only the pin that belongs to this connector, then handle it.
	// Using a single unified code path (no duplication) keeps flash usage low.
	// bool rcd_pin_high = (connector_id == 1)
	//     ? (bool)DL_GPIO_readPins(GPIOB, DL_GPIO_PIN_5)   // PB5 → Connector 1
	//     : (bool)DL_GPIO_readPins(GPIOB, DL_GPIO_PIN_8);  // PB8 → Connector 2
	// if (rcd_pin_high) {
	// 	// RCD FAULT: Pin HIGH → set flag, send error, emergency shutdown
	// 	// //printf("[C%d] RCD FAULT\n", connector_id);
	// 	error_flags.rcd_triggered = true;
	// 	remote_tx.send_error_flags(error_flags, connector_id);
	// 	power_switch.emergencySwitchOff();
	// } else {
	// 	// RCD OK: Pin LOW → clear flag if previously faulted
	// 	if (error_flags.rcd_triggered) {
	// 		// //printf("[C%d] RCD CLR\n", connector_id);
	// 		error_flags.rcd_triggered      = false;
	// 		last_error_flags.rcd_triggered = false;
	// 	}
	// }
	// ─────────────────────────────────────────────────────────────────────

	// ── PP (Proximity Pilot) detection ──────────────────────────────────────
	// Read PP voltage from ADC and convert to PpState per IEC 61851-1:
	//   NC (not connected): ~3.3V (no cable)
	//   13A: ~2.7V (150Ω resistor to ground)
	//   20A: ~1.8V (480Ω resistor to ground)
	//   32A: ~1.3V (220Ω resistor to ground)
	//   70A: ~0.5V (100Ω resistor to ground)
	//   Fault: 0V (short to ground)
	// ─────────────────────────────────────────────────────────────────────────
	// if (call_count < 3) {
	// 	printf("[C%d] run_state_machine() before vTaskDelay(200ms)\n", connector_id);
	// }
	vTaskDelay(pdMS_TO_TICKS(100));
	// if (call_count < 3) {
	// 	printf("[C%d] run_state_machine() after delay, calling adc.processSamples()\n", connector_id);
	// }
	adc.processSamples();
	// if (call_count++ < 3) {
	// 	printf("[C%d] run_state_machine() after adc.processSamples()\n", connector_id);
	// }
	float pp_voltage = (connector_id == 1) ? adc.getPP_C1() : adc.getPP_C2();
	
	if (pp_voltage > 3.0f) {
		current_pp_state = PpState::PpState_STATE_NC;
		// CP_DBG("[C%d][PP] %.3fV -> NC (Not Connected)\n", connector_id, pp_voltage);
	} else if (pp_voltage > 2.4f && pp_voltage <= 3.0f) {
		current_pp_state = PpState::PpState_STATE_13A;
		// CP_DBG("[C%d][PP] %.3fV -> 13A Cable\n", connector_id, pp_voltage);
	} else if (pp_voltage > 1.4f && pp_voltage <= 2.4f) {
		current_pp_state = PpState::PpState_STATE_20A;
		// CP_DBG("[C%d][PP] %.3fV -> 20A Cable\n", connector_id, pp_voltage);
	} else if (pp_voltage > 1.0f && pp_voltage <= 1.4f) {
		current_pp_state = PpState::PpState_STATE_32A;
		// CP_DBG("[C%d][PP] %.3fV -> 32A Cable\n", connector_id, pp_voltage);
	} else if (pp_voltage > 0.3f && pp_voltage <= 1.0f) {
		current_pp_state = PpState::PpState_STATE_70A;
		// CP_DBG("[C%d][PP] %.3fV -> 70A Cable\n", connector_id, pp_voltage);
	} else {
		current_pp_state = PpState::PpState_STATE_FAULT;
		// CP_DBG("[C%d][PP] %.3fV -> FAULT (Short to ground)\n", connector_id, pp_voltage);
	}

	// Stop lock motor after timeout
	check_lock();
	// If power was just revoked, cut it immediately
	if (not power_on_allowed and last_power_on_allowed) {
		pending_power_off = true;
	}
	last_power_on_allowed = power_on_allowed;
	
	if (!read_from_car(&current_state)) {
		// UART_DBG("Nothing read from car\n");
		//printf("Not Read the Current State\n");
		invalid_cp_count++;

		if (invalid_cp_count < 5) {
			// Transient glitch — use last known state and continue
			current_state = last_valid_state;
			//printf("CP unstable, using last known state (count=%d)\n", invalid_cp_count);
		} else if (invalid_cp_count == 5) {
			// Genuinely unstable — still use last known state but warn
			//printf("CP consistently invalid — holding last known state\n");
			current_state = last_valid_state;
		} else {
			// Beyond 5 — keep using last known state
			current_state = last_valid_state;
			//printf("CP still invalid (count=%d) — holding state\n", invalid_cp_count);
		}
	} else {
		// Valid read — reset counter and save state
		invalid_cp_count = 0;
		last_valid_state = current_state;
	}
	// --- Replugging logic ---
	if (replugging_start) {
		//printf("Replug Start\n");
		replugging_start          = false;
		replugging_in_progress    = true;
		replugging_in_progress_F  = true;
		replugging_in_progress_HI = false;
		pwm_F();
	}

	if (replugging_in_progress) {
		//printf("Progress\n");
		if (replugging_in_progress_F && (replugging_timer_F -= 50) <= 0) {
			disable();
			replugging_in_progress_F  = false;
			replugging_in_progress_HI = true;
		}
		if (replugging_in_progress_HI && (replugging_timer_HI -= 50) <= 0) {
			enable();
			replugging_in_progress_HI = false;
			replugging_in_progress    = false;
		}
	}
	// =========================================================
	//  STATE MACHINE
	// =========================================================
	switch (current_state) {
	// ---------------------------------------------------------
	case InternalCPState::A:
	// Car unplugged — reset everything
	// ---------------------------------------------------------
		pwm_off();
		pending_power_off = true;
		pending_dc_off    = true;  
		// pending_pre_off   = true;
		// UART_DBG("After...Lock\n");
		connector_lock(0);
		// UART_DBG("Before...Lock\n");
		error_flags.rcd_triggered = false;
		error_flags.diode_fault   = false;
		diode_fault_counter       = 0;
		cp_lo_stable_count        = 0;
		use_three_phase_confirmed = use_three_phase;
		power_switch.resetEmergencySwitchOff();
		power_switch.setPreCoil(true);
		// UART_DBG("After...Reset\n");
		// rcd.reset();
		// UART_DBG("Before...Lock\n");
		//printf("[A] Unplugged — all reset\n");
		break;

	// ---------------------------------------------------------
	case InternalCPState::B:
	// Car plugged in, not ready — lock connector, wait
	// ---------------------------------------------------------
		connector_lock(1);
		error_flags.diode_fault = false;
		diode_fault_counter     = 0;
		cp_lo_stable_count      = 0;
		pending_power_off = true;
		pending_dc_off    = true;   // DC coil must also be open in state B
		break;

	// ---------------------------------------------------------
	case InternalCPState::C:
	case InternalCPState::D:
	// Car ready to charge.
	// Contactor closes only when ALL conditions are met:
	//   1. PWM is running
	//   2. power_on_allowed is true
	//   3. No error flags (rcd_triggered / diode_fault)
	// ---------------------------------------------------------
		connector_lock(1);
		// //printf("[C] Entered C/D state — pwm_running=%d last_pwm_running=%d\n",
		    //    pwm_running, last_pwm_running);
		if (stateC_timer_tick == 0) {
			// First entry — initialise
			stateC_timer_tick  = xTaskGetTickCount();
			stateC_countdown   = 5;
		} else if ((TickType_t)(xTaskGetTickCount() - stateC_timer_tick) >= pdMS_TO_TICKS(1000)) {
			stateC_timer_tick = xTaskGetTickCount();   // reset 1-second tick
			stateC_countdown--;
			if (stateC_countdown <= 0) {
				stateC_countdown = 1;
				stateC_countdown = 5;
			} else {
				remote_tx.send_keep_alive();
			}
		}

		if (!pwm_running) {
			// PWM just stopped — start 10s grace timer, then cut power
			if (last_pwm_running) {
				start_timer(10000);
			}
			if (timer_elapsed()) {
				pending_power_off = true;
				connector_lock(0);
			}
		} else {
			if (power_on_allowed && !error_flags.rcd_triggered && !error_flags.diode_fault) {
				if (!power_switch.isOn()) {
					pending_power_on    = true;
					pending_three_phase = use_three_phase_confirmed;
				}
			} else {
				// If diode_fault is the only reason, and contactor is already ON,
				// do NOT cut power — it is a false fault from cp_lo drift
				if (error_flags.diode_fault && power_switch.isOn()) {
					diode_fault_counter = 0;
				} else {
					pending_power_off = true;
				}
			}
		}
		break;

	// ---------------------------------------------------------
	case InternalCPState::E:
	case InternalCPState::F:
		error_flags.diode_fault = false;
		diode_fault_counter     = 0;
		cp_lo_stable_count      = 0;
		pending_power_off = true;
		//printf("[E/F] Error state — power OFF\n");
		break;

	// ---------------------------------------------------------
	case InternalCPState::DF:
		// Only treat as real fault if contactor is NOT already ON.
		// If contactor is ON, this is a false fault from cp_lo drift — ignore it.
		if (power_switch.isOn()) {
			//printf("[DF] Ignored — contactor ON, false fault from cp_lo drift\n");
			error_flags.diode_fault = false;
			diode_fault_counter     = 0;
			current_state           = InternalCPState::C; // stay in C
		} else {
			error_flags.diode_fault = true;
			pending_power_off = true;
			//printf("[DF] Diode fault CONFIRMED — power OFF (deferred)\n");
		}
		break;

	// ---------------------------------------------------------
	case InternalCPState::Disabled:
		power_on_allowed        = false;
		error_flags.diode_fault = false;
		diode_fault_counter     = 0;
		cp_lo_stable_count      = 0;
		pending_power_off = true;
		//printf("[Disabled] Waiting to be enabled\n");
		break;

	default:
		//printf("[??] Unknown CP state\n");
		break;
	}

	last_pwm_running = pwm_running;
	//printf("runstateexit\n");
}

// ---------------------------------------------------------------------------
//  PWM control
// ---------------------------------------------------------------------------
void ControlPilot::pwm_off() {
    DEBUG_PRINT("[C%d] PWM off\n", connector_id);
	control_pilot_hal.setPWM(1.01);
	pwm_duty_cycle = 1.;
	pwm_running = false;
}

void ControlPilot::pwm_on(float dc) {
	control_pilot_hal.setPWM(dc);
	pwm_duty_cycle = dc;
	pwm_running = true;
}

void ControlPilot::replug(unsigned int t) {
	replugging_timer_F  = t;
	replugging_timer_HI = t;
	replugging_start    = true;
}

void ControlPilot::pwm_F() {
	// EVSE error — constant -12V signal on CP
	DEBUG_PRINT("[C%d] pwm_F()\n", connector_id);
	control_pilot_hal.setPWM(0.);
	pwm_duty_cycle = 0.;
	current_state  = InternalCPState::F;
	pwm_running    = false;
}

void ControlPilot::enable() {
	current_state = InternalCPState::A;
	pwm_off();
	control_pilot_hal.enableCP();
}

void ControlPilot::disable() {
	current_state = InternalCPState::Disabled;
	pwm_off();
	control_pilot_hal.disableCP();
}

// ---------------------------------------------------------------------------
//  CP signal reading
//
//  Fix 1 — State determined from cp_hi FIRST, diode check is secondary.
//  Fix 2 — Diode fault requires DIODE_FAULT_THRESHOLD consecutive bad reads.
//  Fix 3 — Diode check suppressed for CONTACTOR_BLANK_MS after contactor
//           switches to avoid false trips from switching transients.
//  Fix 4 — cp_lo stability check: skip diode check if cp_lo is actively
//           drifting (capacitor charging) rather than settled at -12V.
// ---------------------------------------------------------------------------
bool ControlPilot::read_from_car(InternalCPState *cp) {
	// UART_DBG("read_from_car\n");
	bool cp_signal_valid = false;
	//printf("read_from_car\n");
	if (control_pilot_hal.readCPSignal()) {
		// UART_DBG("readCPSignal\n");
		vTaskDelay(pdMS_TO_TICKS(100));
		// for (volatile uint32_t d = 0; d < 6400; d++);
		cp_lo = control_pilot_hal.getCPLo();
		cp_hi = control_pilot_hal.getCPHi();
		vTaskDelay(pdMS_TO_TICKS(100));
		// for (volatile uint32_t d = 0; d < 6400; d++);
		// CP_DBG("[C%d][CP_READ] cp_hi=%.2f cp_lo=%.2f\n", connector_id, cp_hi, cp_lo);
		if (*cp == InternalCPState::Disabled)
			return true; // stay in Disabled independent of measurement
		else
			cp_signal_valid = true;
	}
	// UART_DBG("after readCPSignal\n");
	//printf("after readCPSignal\n");
	if (!cp_signal_valid)
		return false;

	// 1. E state — CP shorted to PE
	if (is_voltage_in_range(cp_hi, 0.)) {
		//printf("[CP_READ] State E: CP shorted (0V)\n");
		*cp = InternalCPState::E;
		return true;
	}

	// 2. Determine state from cp_hi voltage
	if (cp_hi > 12.0 && cp_hi < 15.0) {
		DEBUG_PRINT("[CP_READ] State A: EV not connected (+12V)\n");
		*cp = InternalCPState::A;
	} else if (cp_hi > 8.0 && cp_hi < 12.0) {
		DEBUG_PRINT("[CP_READ] State B: EV connected, not charging (+9V)\n");
		*cp = InternalCPState::B;
	} else if (cp_hi > 5.0 && cp_hi < 8.0) {
		DEBUG_PRINT("[CP_READ] State C: EV ready for charging (+6V)\n");
		*cp = InternalCPState::C;
	} else if (is_voltage_in_range(cp_hi, 3.)) {
		DEBUG_PRINT("[CP_READ] State D: EV requires ventilation (+3V)\n");
		*cp = InternalCPState::D;
	} else if (is_voltage_in_range(cp_hi, -12.)) {
		//printf("[CP_READ] State F: Fault detected (-12V)\n");
		*cp = InternalCPState::F;
	} else {
		DEBUG_PRINT("[CP_READ] Unknown CP voltage %.2fV -> invalid state\n", cp_hi);
		return false;
	}

	// 3. Diode check — only for B/C/D states when PWM is running.
	if (pwm_running &&
	    (*cp == InternalCPState::B ||
	     *cp == InternalCPState::C ||
	     *cp == InternalCPState::D)) {

		// Fix 4: cp_lo stability check.
		// If cp_lo is drifting more than CP_LO_STABLE_TOLERANCE per reading,
		// the ADC is still settling (capacitor charging) — skip diode check.
		if (fabsf(cp_lo - last_cp_lo) < CP_LO_STABLE_TOLERANCE) {
			cp_lo_stable_count++;
		} else {
			cp_lo_stable_count = 0;
			//printf("[CP_READ] cp_lo drifting (%.2f -> %.2f) — skipping diode check\n",last_cp_lo, cp_lo);
		}
		last_cp_lo = cp_lo;

		bool cp_lo_is_stable = (cp_lo_stable_count >= CP_LO_STABLE_THRESHOLD);

		// Fix 3: Contactor blanking window check.
		bool in_blanking_window = (contactor_switch_tick != 0) &&
		    ((xTaskGetTickCount() - contactor_switch_tick) < pdMS_TO_TICKS(CONTACTOR_BLANK_MS));

		if (in_blanking_window) {
			DEBUG_PRINT("[CP_READ] In contactor blanking window — skipping diode check\n");
			diode_fault_counter = 0;
		} else if (!cp_lo_is_stable) {
			// cp_lo still drifting — do not evaluate diode fault yet
			diode_fault_counter = 0;
		} else if (!is_voltage_in_range(cp_lo, -12.)) {
			// cp_lo is stable but NOT at -12V — real diode fault candidate
			if (is_voltage_in_range(cp_hi + cp_lo, 0.)) {
				diode_fault_counter++;

				if (diode_fault_counter >= DIODE_FAULT_THRESHOLD) {
					diode_fault_counter = 0;  // reset after confirmation
					*cp = InternalCPState::DF;
				} else {
					// Not confirmed yet — hold previous valid state
					return true;
				}
			} else {
				// cp_lo bad but not classic diode fault pattern — unstable signal
				DEBUG_PRINT("[CP_READ] Invalid signal: cp_hi=%.2f cp_lo=%.2f\n", cp_hi, cp_lo);
				diode_fault_counter = 0;
				return false;
			}
		} else {
			// cp_lo is stable and at -12V — all good, reset counter
			diode_fault_counter = 0;
		}
	}
	// UART_DBG("read_from_car_Exit\n");
	return true;
}

bool ControlPilot::is_voltage_in_range(float voltage, float center) {
	const float interval = 1.1;
	return ((voltage > center - interval) && (voltage < center + interval));
}

// ---------------------------------------------------------------------------
//  Phase / power control
// ---------------------------------------------------------------------------
void ControlPilot::set_three_phases(bool n) {
	use_three_phase           = n;
	use_three_phase_confirmed = n;
}

void ControlPilot::power_on(bool threePhase) {
	bool success = true;
	power_switch.initPWM();
	if (!power_switch.isOn()) {
		if (threePhase) {
			// //printf("Power Three Phase1\n");
			success = power_switch.switchOnThreePhase();
			// //printf("Power Three Phase2 : %d\n", success);
		} else {
			//printf("Power Single Phase\n");
			success = power_switch.switchOnSinglePhase();
		}
		// //printf("WD Restart Power_on\n");
		lock_sw_off_Tick      = xTaskGetTickCount();
		contactor_switch_tick = xTaskGetTickCount(); // start blanking window
		cp_lo_stable_count    = 0;                   // reset stability after contactor switch
	}
}

bool ControlPilot::power_off() {
	bool success = true;
	if (power_switch.isOn()) {
		DEBUG_PRINT("[C%d] power_off\n", connector_id);
		success               = power_switch.switchOff();
		lock_sw_off_Tick      = xTaskGetTickCount();
		contactor_switch_tick = xTaskGetTickCount(); // start blanking window
		cp_lo_stable_count    = 0;                   // reset stability after contactor switch
	}
	return success;
}

// ---------------------------------------------------------------------------
//  Lock motor
// ---------------------------------------------------------------------------
void ControlPilot::check_lock() {
	if (lock_sw_off_Tick != 0 && xTaskGetTickCount() - lock_sw_off_Tick > 1000) {
		DEBUG_PRINT("Check Lock...\n");
		control_pilot_hal.lockMotorOff();
		lock_sw_off_Tick = 0;
	}
}

void ControlPilot::connector_lock(bool lock) {
	if (lock) {
		control_pilot_hal.lockMotorLock();
		remote_tx.send_lock_state(LockState_LOCKED, connector_id);
	} else {
		control_pilot_hal.lockMotorUnlock();
		remote_tx.send_lock_state(LockState_UNLOCKED, connector_id);
	}
}

// ---------------------------------------------------------------------------
//  Over-current
// ---------------------------------------------------------------------------
void ControlPilot::set_over_current(bool o, uint32_t timeout) {
	oc_timeout = timeout;
	if (!overcurrent && o) {
		oc_timeout_tick = xTaskGetTickCount();
	}
	overcurrent = o;
}


// ---------------------------------------------------------------------------
//  Timer helpers
// ---------------------------------------------------------------------------
void ControlPilot::start_timer(uint32_t msecs) {
	timer_countdown = msecs;
	timer_tick      = xTaskGetTickCount();
}

void ControlPilot::stop_timer() {
	timer_tick = 0;
}

bool ControlPilot::timer_elapsed() {
	if (timer_tick == 0)
		return false;
	TickType_t now = xTaskGetTickCount();
	return (TickType_t)(now - timer_tick) > pdMS_TO_TICKS(timer_countdown);
}

// ---------------------------------------------------------------------------
//  Fast-path notification
// ---------------------------------------------------------------------------
void ControlPilot::notifyCoilCommand() {
	/* Called from RemoteControlRX when a critical coil command arrives.
	 * Wakes the ControlPilot task immediately instead of waiting for the
	 * next 100ms polling cycle, achieving <60ms end-to-end response time.
	 * 
	 * xTaskNotifyGive() is safe to call from any task context (not just ISR).
	 * It increments the notification value; ulTaskNotifyTake() will consume it.
	 */
	if (taskHandle != nullptr) {
		xTaskNotifyGive(taskHandle);
	}
}

// ---------------------------------------------------------------------------
//  Allow power on (called externally, e.g. from EVerest)
//  AC-only: this flag is consumed by the CP state machine, which in turn
//  calls power_on()/power_off() below — those only ever touch the AC coil.
// ---------------------------------------------------------------------------
void ControlPilot::allow_power_on(bool p) {
	//printf("[C%d] allow_power_on: %d\n", connector_id, p);
	power_on_allowed = p;
}

// ---------------------------------------------------------------------------
//  Direct DC coil control (called externally from EVerest via a
//  CoilType_COIL_DC1/COIL_DC2 CoilState command).
//
//  This deliberately bypasses power_on_allowed / the CP state machine and
//  goes straight to PowerSwitch::setDcCoil(), so DC coil switching is
//  completely independent of whatever the AC coil is doing.
// ---------------------------------------------------------------------------
void ControlPilot::set_dc_coil(bool on) {
	DEBUG_PRINT("[C%d] set_dc_coil: %d\n", connector_id, (int)on);
	power_switch.setDcCoil(on);
}

void ControlPilot::set_pre_coil(bool on) {
    printf("[C%d] set_pre_coil: %d\n", connector_id, (int)on);
    power_switch.setPreCoil(on);
}