#pragma once

#include<cstdint>

namespace Pitaya::Input
{
	enum class KeyCode : uint32_t
	{
		Mouse0,		// Left mouse button
		Mouse1,		// Right mouse button
		Mouse2,		// Middle mouse button
		Mouse3,		// First side button
		Mouse4,		// Second side button

		// Number keys 0-9
		Key0,
		Key1,
		Key2,
		Key3,
		Key4,
		Key5,
		Key6,
		Key7,
		Key8,
		Key9,

		//A-Z
		A, B, C, D, E, F, J, H, I, G, K, L, M, N, O, P, Q, R, S, T, U, V, W, X, Y, Z,

		Space,			// Space bar
		Semicolon,		// Semicolon key
		Equal,			// Equals key

		LeftBracket,	// Left square bracket
		RightBracket,	// Right square bracket

		Comma,			// Comma key
		Escape,			//ESC
		Enter,			// Enter key
		Tab,			//Tab
		Backspace,		// Backspace key
		Insert,			// Insert key
		Delete,			// Delete key

		Right,			// Right arrow
		Left,			// Left arrow
		Down,			// Down arrow
		UP,				// Up arrow

		PageUp,			// Page Up
		PageDown,		// Page Down

		Home,
		End,

		CapsLock,		// Caps Lock

		//F1-F12
		F1, F2, F3, F4, F5, F6, F7, F8, F9, F10, F11, F12,

		LeftShit,
		LeftControl,
		LeftAlt,
		LeftSuper,

		RightShit,
		RightControl,
		RightAlt,
		RightSuper,

		Invalid
	};

	inline constexpr const size_t KeyCodeCount = static_cast<size_t>(KeyCode::Invalid);
}
