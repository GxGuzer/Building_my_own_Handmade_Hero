#pragma once

#include <stdint.h>

typedef uint8_t  nat8;
typedef uint16_t nat16;
typedef uint32_t nat32;
typedef uint64_t nat64;

typedef int8_t   int8;
typedef int16_t  int16;
typedef int32_t  int32;
typedef int64_t  int64;

typedef float    rat32;
typedef double   rat64;

typedef int32    bool32;

typedef char xs_string[64];
typedef char  s_string[128];
typedef char    string[256];
typedef char  l_string[512];
typedef char xl_string[1024];

#define PI 3.14159265359f

#define Assert(Expression) if(!(Expression)) { \
	*(int *)0 = 0; \
}

#define KB *(1024)
#define MB *(1024 KB)
#define GB *(1024LL MB)
#define TB *(1024 GB)

#define ArrayCount(Array) (sizeof(Array) / sizeof((Array)[0]))

nat32 Truncate64bitsTo32bits(nat64 UInt64) {
	Assert(UInt64 <= 0xFFFFFFFF);
	return (nat32)UInt64;
}

struct color {
	rat32 Red;
	rat32 Green;
	rat32 Blue;
};

struct render_state {
	int32 XOffset;
	int32 YOffset;
	int32 Speed;
};

struct sound_state {
	int32 ToneHertz;
	nat16 ToneVolume;
	rat32 T;
};

struct game_state {
	render_state Render;
	sound_state Sound;
	rat32 PlayerX; // TODO: Pull it out to player struct.
	rat32 PlayerY;
	nat32 TileMapX;
	nat32 TileMapY;
};

struct sound_buffer {
	int32 SamplesPerSecond;
	int32 SampleCount;
	int16 *SampleOut;
	int16 *LastByte;
	nat32 SampleIndex;
	bool32 ReadyToWrite;
};

struct bitmap_buffer {
	void *Memory;
	int32 Width;
	int32 Height;
	int32 BytePerPixel;
	int32 Pitch;
};

struct game_keyboard_state {
	nat32 VirtualKeycode;
	bool32 WithAlt;
	bool32 WasPressed;
	bool32 IsPressed;
};

struct gamepad_button_state {
	int32 TransitionCount;
	bool32 EndedDown;
};

struct NOTEST_gamepad_controller_input {
	union {
		gamepad_button_state GamepadButton[20];
		struct {
			gamepad_button_state StartButton;
			gamepad_button_state SelectButton;
			gamepad_button_state DpadUp;
			gamepad_button_state DpadLeft;
			gamepad_button_state DpadDown;
			gamepad_button_state DpadRight;
			gamepad_button_state AButton;
			gamepad_button_state BButton;
			gamepad_button_state XButton;
			gamepad_button_state YButton;
			gamepad_button_state LeftShoulder;
			gamepad_button_state RightShoulder;
			gamepad_button_state LeftStickUp;
			gamepad_button_state LeftStickLeft;
			gamepad_button_state LeftStickDown;
			gamepad_button_state LeftStickRight;
			gamepad_button_state RightStickUp;
			gamepad_button_state RightStickLeft;
			gamepad_button_state RightStickDown;
			gamepad_button_state RightStickRight;
			
			// All buttons must be above Terminator.
			
			gamepad_button_state Terminator;
		};
	};
	
	bool32 IsConnected;
	bool32 NOTEST_IsAnalog;
	
	rat32 NOTEST_LStickAverageX;
	rat32 NOTEST_LStickAverageY;
	rat32 NOTEST_RStickAverageX;
	rat32 NOTEST_RStickAverageY;

	int8 NOTEST_LTrigger;
	int8 NOTEST_RTrigger;
};

struct NOTEST_gamepad_input {
	gamepad_button_state MouseButtons[5];
	int32 MouseX;
	int32 MouseY;
	int32 Wheel;
	
	NOTEST_gamepad_controller_input NOTEST_GamepadController[5];
};

inline NOTEST_gamepad_controller_input *GetController(NOTEST_gamepad_input *GamepadInput, int32 GamepadIndex) {
	Assert(GamepadIndex < ArrayCount(GamepadInput->NOTEST_GamepadController));
	return &GamepadInput->NOTEST_GamepadController[GamepadIndex];
}

struct tile_map {
	nat32 *Tiles;
};

struct world {
	int32 WorldColumns; // NOTE: a single index would be preferable for sparseness, perhaps?.
	int32 WorldRows;
	int32 TileColumns;
	int32 TileRows;
	rat32 TileSideInMeters; // NOTE: I would prefer to have units that the camera consumes, more like GameMaker's viewports.
	rat32 PH_TileSideInPixels;
	rat32 ViewLeftOffset;
	rat32 ViewTopOffset;
	
	tile_map *TileMaps;
};

struct tile_relative_pos {
	int32 TileMapX;
	int32 TileMapY;
	int32 TileX;
	int32 TileY;
	rat32 X;
	rat32 Y;
};

struct map_relative_pos {
	int32 TileMapX;
	int32 TileMapY;
	rat32 X;
	rat32 Y;
};

#pragma region OS to Game
// TODO: Put here things that are retrieved from the OS.

struct PH_thread_context {
	int32 Placeholder; // NOTE: For future use on multi-threading.
};

/*
IMPORTANT: These functions aren't protective and should not be present on the end code.
For example, the write may be interrupted mid writing thus leading to a corrupt file.
*/
struct DEBUG_file_read {
	nat32 FileSize;
	void *FileContent;
};
typedef DEBUG_file_read DEBUG_read_file(char *FileName);
typedef bool32 DEBUG_write_file(char *FileName, nat32 MemorySize, void *Memory);
typedef void DEBUG_free_file_memory(void *Memory);

struct game_memory {
	bool32 Initialized;
	nat64 PermanentSize;
	void *PermanentPtr; // Memory is required to be initialized to zero, it must be done if the platform layer doesn't do it.
	nat64 VolatileSize;
	void *VolatilePtr;
	
	rat32 SecondsElapsedForFrame;
	
	DEBUG_read_file *DEBUG_ReadFile;
	DEBUG_write_file *DEBUG_WriteFile;
	DEBUG_free_file_memory *DEBUG_FreeFileMemory;
};

#pragma endregion

#pragma region Game to OS
// TODO: Put here things that are sent to the OS.

// NOTE: Remove this stub and set and check the function pointers to zero if there are conflicting tokens.
void GameCodeNotFound() {
	return;
}

typedef void game_update(PH_thread_context *Thread, game_memory *Memory, bitmap_buffer *Buffer, game_keyboard_state *KeyState, NOTEST_gamepad_input *input_);

typedef void game_sound(PH_thread_context *Thread, game_memory *Memory, sound_buffer *Buffer);

#pragma endregion