#ifndef SRC_EVDRIVERS_CPSTATE_H_
#define SRC_EVDRIVERS_CPSTATE_H_

enum class InternalCPState {
	Disabled, A, B, C, D, E, F, DF
};

inline CpState to_CpState(InternalCPState input_state) {
	CpState output_state;

	switch (input_state) {
	case InternalCPState::A:
		// DEBUG_PRINT("CP State: A\n");
		output_state = CpState::CpState_STATE_A;
		break;
	case InternalCPState::B:
		// DEBUG_PRINT("CP State: B\n");
		output_state = CpState::CpState_STATE_B;
		break;
	case InternalCPState::C:
		// DEBUG_PRINT("CP State: C\n");
		output_state = CpState::CpState_STATE_C;
		break;
	case InternalCPState::D:
		// DEBUG_PRINT("CP State: D\n");
		output_state = CpState::CpState_STATE_D;
		break;

	case InternalCPState::E:
		// DEBUG_PRINT("CP State: E\n");
		output_state = CpState::CpState_STATE_E;
		break;
	case InternalCPState::F:
		// DEBUG_PRINT("CP State: F\n");
		output_state = CpState::CpState_STATE_F;
		break;
	default:
		// DEBUG_PRINT("CP State: F\n");
		output_state = CpState::CpState_STATE_F;
		break;
	}

	return output_state;
}
#endif // SRC_EVDRIVERS_CPSTATE_H_
