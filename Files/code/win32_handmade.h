#include <Windows.h>
#include <Xinput.h>
#include <xaudio2.h>
#include <dsound.h>
#include <stdio.h>

// WARNING: This type of string outputting is problematic, it assumes a long enough buffer and the formats may access what it shouldn't on the stack.
#define DEBUG_TIME char StringBuffer[1 KB]; \
sprintf(StringBuffer, "Time per frame: %.03fms Time computing: %.03fms\nFPS: %.03f MCPF: %.03f\n---\n", TotalTimeElapsedInMiliseconds, TimeComputingInMiliseconds, FPS, MegaCyclesPerFrame); \
OutputDebugString(StringBuffer);
// WARNING: This type of string outputting is problematic, it assumes a long enough buffer and the formats may access what it shouldn't on the stack.
#define DEBUG_AUDIO char StringBuffer[1 KB]; \
sprintf(StringBuffer, "Frame time: %.03fms\nPC: %u WC: %u Lock: %u Length: %u\nLatency: %.03fms SD: %d\n---\n", TotalTimeElapsedInMiliseconds, SoundPlayCursor, SoundWriteCursor, WriteRegionOffset, WriteRegionLength, DEBUG_SoundLatency, DEBUG_SampleLatency); \
OutputDebugString(StringBuffer);

// TODO: Perhaps some more sofisticated debug functions?

struct win32_bitmap_buffer {
	BITMAPINFO Info;
	void *Memory;
	int32 Width;
	int32 Height;
	int32 BytePerPixel;
	int32 Pitch;
};

struct client_window_dimension {
	int32 Width;
	int32 Height;
};

typedef HRESULT WINAPI my_direct_sound_create(LPCGUID pcGuidDevice, LPDIRECTSOUND *ppDS, LPUNKNOWN pUnkOuter);

struct sound_output_config {
	int32 SamplePerSeconds;
	int32 BytesPerSample;
	int32 BytesPerSeconds;
	int32 BufferSeconds;
	int32 BufferSize;
	nat32 SafetyMargin;
	int32 SampleCount;
	int32 ChunkSize;
	int32 ChunkCount;
	int32 ChunkIndex;
	nat32 LastChunk;
	nat32 RunningSampleIndex;
	bool32 SoundIsPlaying;
};

struct DEBUG_sound_cursor_markers {
	DWORD DEBUG_OutputPlayCursor;
	DWORD DEBUG_OutputWriteCursor;
	DWORD DEBUG_OffsetLocked;
	DWORD DEBUG_TargetCursor;
	DWORD DEBUG_FrameBoundaryTarget;
	DWORD DEBUG_FlipPlayCursor;
	DWORD DEBUG_FlipWriteCursor;
};

struct win32_game_code {
	HMODULE GameCodeDLL;
	game_update *Update;
	game_sound *Sound;
	FILETIME LastWriteTime;
};

struct win32_replay_buffer {
	HANDLE FileHandle;
	HANDLE FileMap;
	l_string InputRecordFileName;
	void *MemoryBlock;
};

struct win32_state {
	nat64 TotalSize;
	void *GameMemoryBlock;
	win32_replay_buffer ReplayBuffers[4];
	
	char *InputRecordFileName;
	HANDLE InputRecordFileHandle;
	int32 RecordingIndex;
	HANDLE InputPlaybackFileHandle;
	int32 PlayingIndex;
};
