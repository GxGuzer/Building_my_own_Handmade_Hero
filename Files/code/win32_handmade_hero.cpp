#include "handmade.h"
#include "win32_handmade.h"
//TODO: Make a console "catch" for errors.
//TODO: Make a debug console with iostream.

bool Running = false;

static bool32 DEBUG_GlobalPause;

static int64 CountFrequency;

inline LARGE_INTEGER GetSystemTimeStamp() {
	LARGE_INTEGER TimeStamp;
	QueryPerformanceCounter(&TimeStamp);
	return TimeStamp;
}

inline rat32 GetMilisecondsElapsed(LARGE_INTEGER Start, LARGE_INTEGER End) {
	rat32 MilisecondsElapsed = (rat32)((1000.0f * (End.QuadPart - Start.QuadPart)) / CountFrequency);
	return MilisecondsElapsed;
}

#pragma region RENDER
/*
###################################################################################################
#
# RENDER
#
###################################################################################################
*/

// Bitmap variables and functions.

static win32_bitmap_buffer GlobalBackbuffer;

client_window_dimension GetClientWindowDimension(HWND WindowHandle) {
	client_window_dimension ClientWindowDimension;

	RECT ClientRect;
	GetClientRect(WindowHandle, &ClientRect);
	ClientWindowDimension.Width = ClientRect.right - ClientRect.left;
	ClientWindowDimension.Height = ClientRect.bottom - ClientRect.top;

	return ClientWindowDimension;
}

// Bitmap creation and manipulation.
static void ResizeDIBSection(win32_bitmap_buffer *Buffer, int32 Width, int32 Height) {

	if(Buffer->Memory) {
		VirtualFree(Buffer->Memory, NULL, MEM_RELEASE);
	}

	Buffer->Width = Width;
	Buffer->Height = Height;
	Buffer->BytePerPixel = 4;

	Buffer->Info.bmiHeader.biSize = sizeof(Buffer->Info.bmiHeader);
	Buffer->Info.bmiHeader.biWidth = Buffer->Width;
	Buffer->Info.bmiHeader.biHeight = -Buffer->Height;
	Buffer->Info.bmiHeader.biPlanes = 1;
	Buffer->Info.bmiHeader.biBitCount = 32;
	Buffer->Info.bmiHeader.biCompression = BI_RGB;

	Buffer->Pitch = Width * Buffer->BytePerPixel;

	// Memory sizing considering a padding for memory alignment.
	int32 BitmapMemorySize = (Buffer->Width * Buffer->Height) * Buffer->BytePerPixel;
	Buffer->Memory = VirtualAlloc(NULL, BitmapMemorySize, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
	// Memory allocated and pointer stored.

	// This function have a chance to be cleared.
}

static void DisplayBuffer(HDC DeviceContext, int32 WindowWidth, int32 WindowHeight, win32_bitmap_buffer Buffer) {
	int32 OffsetX = 10;
	int32 OffsetY = 10;
	StretchDIBits(DeviceContext, OffsetX, OffsetY, Buffer.Width, Buffer.Height, 0, 0, Buffer.Width, Buffer.Height, Buffer.Memory, &Buffer.Info, DIB_RGB_COLORS, SRCCOPY);
}
#pragma endregion

#pragma region SOUND
/*
###################################################################################################
#
# SOUND
#
###################################################################################################
*/

LPDIRECTSOUNDBUFFER GlobalSecondarySoundBuffer;

// Load the sound library and creates sound buffers if succeed.
static void LoadSoundLib(HWND WindowHandle, int32 BufferSize, int32 SamplesPerSecond) {
	// TODO: Make the first attempt of sound be with the modern sound API (XAudio2).

	DWORD Error;

	HMODULE SoundLibLoad = LoadLibrary("dsound.dll");
	if(SoundLibLoad) {
		my_direct_sound_create *MyDirectSoundCreate = (my_direct_sound_create *)GetProcAddress(SoundLibLoad, "DirectSoundCreate");
		
		LPDIRECTSOUND DirectSoundObject;
		if(SUCCEEDED(MyDirectSoundCreate(0, &DirectSoundObject, 0))) {
			if(SUCCEEDED(DirectSoundObject->SetCooperativeLevel(WindowHandle, DSSCL_PRIORITY))) {

				WAVEFORMATEX WaveFormatex = {};
				WaveFormatex.wFormatTag = WAVE_FORMAT_PCM;
				WaveFormatex.nChannels = 2;
				WaveFormatex.nSamplesPerSec = SamplesPerSecond;
				WaveFormatex.wBitsPerSample = 16;
				WaveFormatex.nBlockAlign = WaveFormatex.nChannels * WaveFormatex.wBitsPerSample / 8;
				WaveFormatex.nAvgBytesPerSec = WaveFormatex.nSamplesPerSec * WaveFormatex.nBlockAlign;
				
				// "Create" a primary sound buffer.
				LPDIRECTSOUNDBUFFER PrimarySoundBuffer;
				DSBUFFERDESC PrimarySoundBufferDescription = {};
				PrimarySoundBufferDescription.dwSize = sizeof(PrimarySoundBufferDescription);
				PrimarySoundBufferDescription.dwFlags = DSBCAPS_PRIMARYBUFFER;   
				PrimarySoundBufferDescription.guid3DAlgorithm = GUID_NULL;
				// the members dwBufferBytes and lpwfxFormat are 0.
				if(SUCCEEDED(DirectSoundObject->CreateSoundBuffer(&PrimarySoundBufferDescription, &PrimarySoundBuffer, 0))) {
					
					if(SUCCEEDED(PrimarySoundBuffer->SetFormat(&WaveFormatex))) {
						// Buffer format set.
					}else {
						// ERROR CATCH.
						Error = GetLastError();
					}
				}else {
					// ERROR CATCH.
					Error = GetLastError();
				}

				// "Create" a secondary sound buffer. 
				DSBUFFERDESC SecondarySoundBufferDescription = {};
				SecondarySoundBufferDescription.dwSize = sizeof(SecondarySoundBufferDescription);
				SecondarySoundBufferDescription.dwFlags = 0; // maybe put the flag DSBCAPS_GETCURRENTPOSITION2.
				SecondarySoundBufferDescription.dwBufferBytes = BufferSize;
				SecondarySoundBufferDescription.lpwfxFormat = &WaveFormatex;
				SecondarySoundBufferDescription.guid3DAlgorithm = GUID_NULL;
				if(SUCCEEDED(DirectSoundObject->CreateSoundBuffer(&SecondarySoundBufferDescription, &GlobalSecondarySoundBuffer, 0))) {
					// Secondary buffer created.
				}else {
					// ERROR CATCH.
					Error = GetLastError();
				}
			}else {
			// ERROR CATCH.
			Error = GetLastError();
			}

		}else {
			// ERROR CATCH.
			Error = GetLastError();
		}
	}else {
		// ERROR CATCH.
		Error = GetLastError();
	}

	// BufferSize goes on secondary buffer.

	// Start playing.
}

static void ClearSoundBuffer(sound_output_config *SoundOutputConfig) {
	void *FirstWriteRegionPointer;
	DWORD FirstWriteRegionLength;
	void *SecondWriteRegionPointer;
	DWORD SecondWriteRegionLength;
	HRESULT LockResult = GlobalSecondarySoundBuffer->Lock(0, SoundOutputConfig->BufferSize, &FirstWriteRegionPointer, &FirstWriteRegionLength, &SecondWriteRegionPointer, &SecondWriteRegionLength, 0);
	if(SUCCEEDED(LockResult)) {
		int8 *SampleOutput = (int8 *)FirstWriteRegionPointer;
		for(nat32 ByteIndex = 0; ByteIndex < FirstWriteRegionLength; ByteIndex++) {
			*SampleOutput = 0;
		}
		SampleOutput = (int8 *)SecondWriteRegionPointer;
		for(nat32 ByteIndex = 0; ByteIndex < SecondWriteRegionLength; ByteIndex++) {
			*SampleOutput = 0;
		}
		GlobalSecondarySoundBuffer->Unlock(FirstWriteRegionPointer, FirstWriteRegionLength, SecondWriteRegionPointer, SecondWriteRegionLength);
	}
}

static void FillSoundBuffer(sound_output_config *SoundOutputConfig, DWORD WriteRegionOffset, DWORD WriteRegionLength, sound_buffer *SourceBuffer) {
	void *FirstWriteRegionPointer;
	DWORD FirstWriteRegionLength;
	void *SecondWriteRegionPointer;
	DWORD SecondWriteRegionLength;
	HRESULT LockResult = GlobalSecondarySoundBuffer->Lock(WriteRegionOffset, WriteRegionLength, &FirstWriteRegionPointer, &FirstWriteRegionLength, &SecondWriteRegionPointer, &SecondWriteRegionLength, 0);
	if(SUCCEEDED(LockResult)) {
		
		DWORD FirstRegionSampleCounter = FirstWriteRegionLength / SoundOutputConfig->BytesPerSample;
		int16 *SampleOutput = (int16 *)FirstWriteRegionPointer;
		int16 *SampleSource = SourceBuffer->SampleOut;

		for(DWORD SampleIndex = 0; SampleIndex < FirstRegionSampleCounter; SampleIndex++) {
			*SampleOutput++ = *SampleSource++;
			*SampleOutput++ = *SampleSource++;
			
			SoundOutputConfig->RunningSampleIndex++;
		}

		DWORD SecondRegionSampleCounter = SecondWriteRegionLength / SoundOutputConfig->BytesPerSample;
		SampleOutput = (int16 *)SecondWriteRegionPointer;
		
		for(DWORD SampleIndex = 0; SampleIndex < SecondRegionSampleCounter; SampleIndex++) {
			*SampleOutput++ = *SampleSource++;
			*SampleOutput++ = *SampleSource++;
			
			SoundOutputConfig->RunningSampleIndex++;
		}
		
		GlobalSecondarySoundBuffer->Unlock(FirstWriteRegionPointer, FirstWriteRegionLength, SecondWriteRegionPointer, SecondWriteRegionLength);
		// OutputDebugString("Buffer filled.\n");
	}else {
		// OutputDebugString("Buffer failed.\n");
	}
}
#pragma endregion

#pragma region INPUT
/*
###################################################################################################
#
# INPUT
#
###################################################################################################
*/

DWORD WINAPI ThereAreNoXInputLib(DWORD dwUserIndex, XINPUT_STATE* pState) {
	return ERROR_DEVICE_NOT_CONNECTED;
}

typedef DWORD WINAPI xinput_get_state(DWORD dwUserIndex, XINPUT_STATE* pState);
static xinput_get_state *XInputGetStatePointer = ThereAreNoXInputLib;
#define XInputGetState XInputGetStatePointer

typedef DWORD WINAPI xinput_set_state(DWORD dwUserIndex, XINPUT_STATE* pState);
static xinput_set_state *XInputSetStatePointer = ThereAreNoXInputLib;
#define XInputSetState XInputSetStatePointer

static void LoadXInputLib() {
	HMODULE XInputLibLoad = LoadLibrary("xinput1_4.dll");
	if(XInputLibLoad) {
		XInputGetStatePointer = (xinput_get_state *)GetProcAddress(XInputLibLoad, "XInputGetState");
		XInputSetStatePointer = (xinput_set_state *)GetProcAddress(XInputLibLoad, "XInputSetState");
	}else {
		XInputLibLoad = LoadLibrary("xinput1_3.dll");
		if(XInputLibLoad) {
			XInputGetStatePointer = (xinput_get_state *)GetProcAddress(XInputLibLoad, "XInputGetState");
			XInputSetStatePointer = (xinput_set_state *)GetProcAddress(XInputLibLoad, "XInputSetState");
		}
	}
}

static void ProcessKeyboardButton(gamepad_button_state *NewButtonState, bool32 IsPressed) {
	if(NewButtonState->EndedDown != IsPressed) {
		NewButtonState->EndedDown = IsPressed;
		++NewButtonState->TransitionCount;
	}
}

static void NOTEST_ProcessDigitalButton(WORD buttons_state, nat16 button_bitmask, gamepad_button_state *old_button_state, gamepad_button_state *new_button_state) {
	new_button_state->EndedDown = ((buttons_state & button_bitmask) == button_bitmask);
	new_button_state->TransitionCount = (old_button_state->EndedDown != new_button_state->EndedDown) ? 1 : 0;
}

static rat32 NOTEST_ProcessAnalogicStick(SHORT HardwareStickValue, SHORT DeadZoneConstant) {
	rat32 StickValue = 0;
	
	if(HardwareStickValue < -DeadZoneConstant) {
		StickValue = ((rat32)HardwareStickValue + (rat32)DeadZoneConstant) / (32768.0f - (rat32)DeadZoneConstant);
	}else if(HardwareStickValue > DeadZoneConstant) {
		StickValue = ((rat32)HardwareStickValue - (rat32)DeadZoneConstant) / (32768.0f - (rat32)DeadZoneConstant);
	}
	
	return StickValue;
}

static inline void ClearInput(NOTEST_gamepad_input *Input) {
	for(int32 ControllerIndex = 0; ControllerIndex < ArrayCount(Input->NOTEST_GamepadController); ControllerIndex++) {
		NOTEST_gamepad_controller_input *CurrentController = GetController(Input, ControllerIndex);
		*CurrentController = {};
	}
}

#pragma endregion

#pragma region FILE I/O
/*
###################################################################################################
#
# FILE I/O
#
###################################################################################################
*/

void DEBUG_FreeFileMemory(void *Memory) {
	VirtualFree(Memory, 0, MEM_RELEASE);
}

DEBUG_file_read DEBUG_ReadFile(char *FileName) {
	DEBUG_file_read FileRead = {};
	HANDLE FileHandle = CreateFile(FileName, GENERIC_READ, FILE_SHARE_READ, 0, OPEN_EXISTING, 0, 0);
	if(FileHandle == INVALID_HANDLE_VALUE) {
		// ERROR CATCH.
		return FileRead;
	}

	LARGE_INTEGER FileSize;
	int32 GetSizeSuccess = GetFileSizeEx(FileHandle, &FileSize);
	if(!GetSizeSuccess) {
		// ERROR CATCH.
		return FileRead;
	}
	
	FileRead.FileSize = Truncate64bitsTo32bits(FileSize.QuadPart);
	DWORD BytesRead;
	FileRead.FileContent = VirtualAlloc(0, FileRead.FileSize, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
	bool32 ReadFileSuccess = (ReadFile(FileHandle, FileRead.FileContent, FileRead.FileSize, &BytesRead, 0) && (BytesRead == FileRead.FileSize));
	if(ReadFileSuccess) {
		// Successfully read the file.
	}else {
		// ERROR CATCH.
		DEBUG_FreeFileMemory(FileRead.FileContent);
		FileRead = {};
	}

	CloseHandle(FileHandle);
	return FileRead;
}

bool32 DEBUG_WriteFile(char *FileName, nat32 MemorySize, void *Memory) {
	bool32 WriteSuccess = false;
	HANDLE FileHandle = CreateFile(FileName, GENERIC_WRITE, 0, 0, CREATE_ALWAYS, 0, 0);
	if(FileHandle == INVALID_HANDLE_VALUE) {
		// ERROR CATCH.
		WriteSuccess = false;
		return WriteSuccess;
	}

	DWORD BytesWritten;
	bool32 WriteFileSuccess = (WriteFile(FileHandle, Memory, MemorySize, &BytesWritten, 0) && (BytesWritten == MemorySize));
	if(WriteFileSuccess) {
		// Written a file successfully.
		WriteSuccess = true;
	}else {
		// ERROR CATCH.
		WriteSuccess = false;
	}
	CloseHandle(FileHandle);
	return WriteSuccess;
}

#pragma endregion

#pragma region GAME IMPORT
/*
###################################################################################################
#
# GAME IMPORT
#
###################################################################################################
*/

inline FILETIME GetFileWriteTime(char *FileName) {
	FILETIME LastWriteTime = {};
	WIN32_FILE_ATTRIBUTE_DATA FileData = {};
	if(GetFileAttributesEx(FileName, GetFileExInfoStandard, &FileData)) {
		LastWriteTime = FileData.ftLastWriteTime;
	}
	return LastWriteTime;
}

static win32_game_code LoadGameCode(char *SourceFilePath, char *TempFilePath) {
	win32_game_code GameCode = {};
	CopyFile(SourceFilePath, TempFilePath, false);
	GameCode.LastWriteTime = GetFileWriteTime(SourceFilePath);
	GameCode.GameCodeDLL = LoadLibrary(TempFilePath);
	if(GameCode.GameCodeDLL) {
		GameCode.Update = (game_update *)GetProcAddress(GameCode.GameCodeDLL, "GameUpdate");
		GameCode.Sound = (game_sound *)GetProcAddress(GameCode.GameCodeDLL, "GameSoundOutput");
	}
	if(!(GameCode.Update && GameCode.Sound)) {
		GameCode.Update = (game_update *)GameCodeNotFound;
		GameCode.Sound = (game_sound *)GameCodeNotFound;
	}
	return GameCode;
}

static void UnloadGameCode(win32_game_code *GameCode) {
	if(GameCode->GameCodeDLL) {
		bool32 DLLIsFree = FreeLibrary(GameCode->GameCodeDLL);
		if(DLLIsFree) {
			GameCode->GameCodeDLL = 0;
			GameCode->Update = (game_update *)GameCodeNotFound;
			GameCode->Sound = (game_sound *)GameCodeNotFound;
		}
	}
}

#pragma endregion

#pragma region MISC
/*
###################################################################################################
#
# MISC
#
###################################################################################################
*/

/* DEACTIVATED
static void DEBUG_DrawVerticalLine(win32_bitmap_buffer *Backbuffer, int X, int Top, int Bottom, nat32 Color) {
	
	nat8 *Pixel = ((nat8 *)(Backbuffer->Memory) + (X * Backbuffer->BytePerPixel) + (Top * Backbuffer->Pitch));
	
	for(int Y = Top; Y < Bottom; Y++) {
		*(nat32 *)Pixel = Color;
		Pixel += Backbuffer->Pitch;
	}
}

static void DEBUG_DisplayAudioImageSync(win32_bitmap_buffer *Backbuffer, DEBUG_sound_cursor_markers *CursorMarkers, int CurrentMarkerIndex, int CursorMarkerArraySize, sound_output_config *SoundConfig) {
	#define AssertLess(DEBUG_VAR) Assert(CursorMarkers[MarkerIndex].DEBUG_VAR < (DWORD)(SoundConfig->BufferSize))
	
	int XPadding = 16;
	int YPadding = 16;
	int LineHeight = 64;
	
	rat32 Coefficient = ((rat32)(Backbuffer->Width - (XPadding * 2)) / (rat32)(SoundConfig->BufferSize));
	
	for(int MarkerIndex = 0; MarkerIndex < CursorMarkerArraySize; MarkerIndex++) {
		AssertLess(DEBUG_FlipPlayCursor);
		AssertLess(DEBUG_FlipWriteCursor);
		AssertLess(DEBUG_OutputPlayCursor);
		AssertLess(DEBUG_OutputWriteCursor);
		AssertLess(DEBUG_OffsetLocked);
		AssertLess(DEBUG_TargetCursor);
		
		int FlipPlayX = ((int)(Coefficient * (rat32)(CursorMarkers[MarkerIndex].DEBUG_FlipPlayCursor)) + XPadding);
		int FlipWriteX = ((int)(Coefficient * (rat32)(CursorMarkers[MarkerIndex].DEBUG_FlipWriteCursor)) + XPadding);
		
		nat32 PlayColor = 0xFFFFFFFF;
		nat32 WriteColor = 0xFF00FFFF;
		nat32 JitterColor = 0xFFFF00FF;
		nat32 FrameBoundaryColor = 0xFF000000;
		
		int Top = YPadding;
		int Bottom = YPadding + LineHeight; // (Backbuffer->Height - YPadding);
		
		DEBUG_DrawVerticalLine(Backbuffer, FlipPlayX, Top, Bottom, PlayColor);
		DEBUG_DrawVerticalLine(Backbuffer, FlipWriteX, Top, Bottom, WriteColor);
		if(MarkerIndex == CurrentMarkerIndex) {
			int OutPlayX = ((int)(Coefficient * (rat32)(CursorMarkers[MarkerIndex].DEBUG_OutputPlayCursor)) + XPadding);
			int OutWriteX = ((int)(Coefficient * (rat32)(CursorMarkers[MarkerIndex].DEBUG_OutputWriteCursor)) + XPadding);
			Top += LineHeight + YPadding;
			Bottom += LineHeight + YPadding;
			int FirstTop = Top;
			DEBUG_DrawVerticalLine(Backbuffer, OutPlayX, Top, Bottom, PlayColor);
			DEBUG_DrawVerticalLine(Backbuffer, OutWriteX, Top, Bottom, WriteColor);
			
			int LockX = ((int)(Coefficient * (rat32)(CursorMarkers[MarkerIndex].DEBUG_OffsetLocked)) + XPadding);
			int TargetX = ((int)(Coefficient * (rat32)(CursorMarkers[MarkerIndex].DEBUG_TargetCursor)) + XPadding);
			Top += LineHeight + YPadding;
			Bottom += LineHeight + YPadding;
			DEBUG_DrawVerticalLine(Backbuffer, LockX, Top, Bottom, PlayColor);
			DEBUG_DrawVerticalLine(Backbuffer, TargetX, Top, Bottom, WriteColor);
			
			int JitterX = ((int)(Coefficient * (rat32)(CursorMarkers[MarkerIndex].DEBUG_FlipPlayCursor + (480 * SoundConfig->BytesPerSample))) + XPadding);
			Top += LineHeight + YPadding;
			Bottom += LineHeight + YPadding;
			DEBUG_DrawVerticalLine(Backbuffer, FlipPlayX, Top, Bottom, PlayColor);
			DEBUG_DrawVerticalLine(Backbuffer, FlipWriteX, Top, Bottom, WriteColor);
			DEBUG_DrawVerticalLine(Backbuffer, JitterX, Top, Bottom, JitterColor);
			
			int FrameX = ((int)(Coefficient * (rat32)(CursorMarkers[MarkerIndex].DEBUG_FrameBoundaryTarget)) + XPadding);
			DEBUG_DrawVerticalLine(Backbuffer, FrameX, FirstTop, Bottom, FrameBoundaryColor);
		}
	}
}
*/
static void ConcatString(char *LeftString, char *RightString, l_string DestString) {
	int32 LStringSize = sizeof(l_string);
	int32 CharCount = 0;
	for(char *Scan = LeftString; *Scan; Scan++) {
		CharCount++;
	}
	for(char *Scan = RightString; *Scan; Scan++) {
		CharCount++;
	}
	if(CharCount < LStringSize) {
		char *TargetCopy = LeftString;
		char *TargetWrite = DestString;
		bool32 RightSide = false;
		while(*TargetCopy) {
			*TargetWrite++ = *TargetCopy++;
			if(!RightSide && !(*TargetCopy)) {
				TargetCopy = RightString;
				RightSide = true;
			}
		}
		*TargetWrite = 0;
	}
}

static void DissectFullPath(l_string FullPath, l_string FolderPath, l_string FileName) {
	char *FileNamePointer = FullPath;
	for(char *Scan = FullPath; *Scan; Scan++) {
		if(*Scan == '\\') {
			FileNamePointer = Scan + 1;
		}
	}
	char *TargetChar = FolderPath;
	for(char *Scan = FullPath; Scan < FileNamePointer; Scan++) {
		*TargetChar++ = *Scan;
	}
	TargetChar = FileName;
	for(char *Scan = FileNamePointer; *Scan; Scan++) {
		*TargetChar++ = *Scan;
	}
}

static win32_replay_buffer *Win32GetReplayBuffer(win32_state *State, int32 Index) {
	Assert(Index > 0);
	Assert(Index < ArrayCount(State->ReplayBuffers));
	win32_replay_buffer *ReplayBuffer = &State->ReplayBuffers[Index];
	return ReplayBuffer;
}

static void Win32SetInputRecordFileName(win32_replay_buffer *ReplayBuffer, int32 ReplayIndex, bool32 IsInput) {
	sprintf(ReplayBuffer->InputRecordFileName, "InputRecord_%d_%s", ReplayIndex, (IsInput) ? "input" : "state");
}

static void Win32BeginRecordInput(win32_state *Win32State, int32 InputIndex) {
	win32_replay_buffer *ReplayBuffer = Win32GetReplayBuffer(Win32State, InputIndex);
	if(!ReplayBuffer->MemoryBlock) {
		return;
	}
	
	Win32State->RecordingIndex = InputIndex;
	Win32SetInputRecordFileName(ReplayBuffer, InputIndex, true);
	Win32State->InputRecordFileHandle = CreateFile(ReplayBuffer->InputRecordFileName, GENERIC_WRITE, 0, 0, CREATE_ALWAYS, 0, 0);
	
	CopyMemory(ReplayBuffer->MemoryBlock, Win32State->GameMemoryBlock, Win32State->TotalSize);
}

static void Win32EndRecordInput(win32_state *Win32State) {
	CloseHandle(Win32State->InputRecordFileHandle);
	Win32State->RecordingIndex = 0;
}

static void Win32BeginInputPlayback(win32_state *Win32State, int32 InputIndex) {
	win32_replay_buffer *ReplayBuffer = Win32GetReplayBuffer(Win32State, InputIndex);
	if(!ReplayBuffer->MemoryBlock) {
		return;
	}
	
	Win32State->PlayingIndex = InputIndex;
	Win32SetInputRecordFileName(ReplayBuffer, InputIndex, true);
	Win32State->InputPlaybackFileHandle = CreateFile(ReplayBuffer->InputRecordFileName, GENERIC_READ, FILE_SHARE_READ, 0, OPEN_EXISTING, 0, 0);
	
	CopyMemory(Win32State->GameMemoryBlock, ReplayBuffer->MemoryBlock, Win32State->TotalSize);
}

static void Win32EndInputPlayback(win32_state *Win32State) {
	CloseHandle(Win32State->InputPlaybackFileHandle);
	Win32State->PlayingIndex = 0;
}

static void Win32RecordInput(win32_state *Win32State, NOTEST_gamepad_input *InputToRecord) {
	DWORD BytesWritten;
	WriteFile(Win32State->InputRecordFileHandle, InputToRecord, sizeof(*InputToRecord), &BytesWritten, 0);
}

static void Win32PlaybackInput(win32_state *Win32State, NOTEST_gamepad_input *InputToPlayback) {
	DWORD BytesRead = 0;
	if(ReadFile(Win32State->InputPlaybackFileHandle, InputToPlayback, sizeof(*InputToPlayback), &BytesRead, 0)) {
		if(BytesRead == 0) {
			int32 PlaybackIndex = Win32State->PlayingIndex;
			Win32EndInputPlayback(Win32State);
			Win32BeginInputPlayback(Win32State, PlaybackIndex);
			ReadFile(Win32State->InputPlaybackFileHandle, InputToPlayback, sizeof(*InputToPlayback), &BytesRead, 0);
		}
	}
}

#pragma endregion

#pragma region WINDOW MESSAGES
/*
###################################################################################################
#
# WINDOW MESSAGES
#
###################################################################################################
*/

// Window procedure to messages.
LRESULT CALLBACK WindowProc(HWND Window, UINT Message, WPARAM WParam, LPARAM LParam) {
	LRESULT Result = 0;
	switch (Message) {
		case WM_SIZE: {
			InvalidateRect(Window, NULL, true);
		}break;

		case WM_DESTROY: {
			// TODO: Error handle with window recreation?
			PostQuitMessage(0); 
		}break;
		
		case WM_PAINT: {
			PAINTSTRUCT Paint;
			HDC DeviceContext = BeginPaint(Window, &Paint);

			client_window_dimension ClientWindowDimension = GetClientWindowDimension(Window);
			PatBlt(DeviceContext, 0, 0, ClientWindowDimension.Width, ClientWindowDimension.Height, BLACKNESS);
			DisplayBuffer(DeviceContext, ClientWindowDimension.Width, ClientWindowDimension.Height, GlobalBackbuffer);

			EndPaint(Window, &Paint);
		}break;

		case WM_CLOSE: {
			/*
			if(MessageBox(Window, "Get Out?", "Close the game?", MB_OKCANCEL) == IDOK) {
			DestroyWindow(Window);
			}*/ 
			DestroyWindow(Window);
			//cout << "Close" << endl;
		}break;

		case WM_KEYDOWN: case WM_KEYUP: case WM_SYSKEYUP: case WM_SYSKEYDOWN: {
			Assert(!"Keyboard input passed through message dispatch.");
			/*
			KeyInput.VirtualKeycode = (nat32)WParam;
			KeyInput.WithAlt = (LParam & (1 << 29));
			KeyInput.WasPressed = (LParam & (1 << 30));
			KeyInput.IsPressed = !(LParam & (1 << 31));
			if(KeyInput.IsPressed && (KeyInput.VirtualKeycode == VK_ESCAPE)) {
				Running = false;
			}
			*/
		}break;

		default: {
			Result = DefWindowProc(Window, Message, WParam, LParam);
		}break;
	}
	return Result;
}

static void WindowMsg(game_keyboard_state KeyInput, NOTEST_gamepad_input *Input, win32_state *Win32State) {
	MSG Message;
	while(PeekMessage(&Message, 0, 0, 0, PM_REMOVE)) {
		// Message handling
		switch(Message.message) {
			case WM_KEYDOWN: case WM_KEYUP: case WM_SYSKEYUP: case WM_SYSKEYDOWN: {
				KeyInput.VirtualKeycode = (nat32)Message.wParam;
				KeyInput.WithAlt = ((Message.lParam >> 29) & 1);
				KeyInput.WasPressed = ((Message.lParam >> 30) & 1);
				KeyInput.IsPressed = !((Message.lParam >> 31) & 1);
				
				NOTEST_gamepad_controller_input *KeyboardController = &Input->NOTEST_GamepadController[0];
				
				if(KeyInput.WasPressed != KeyInput.IsPressed) {
					switch(KeyInput.VirtualKeycode) {
						case 'W': {
							ProcessKeyboardButton(&KeyboardController->LeftStickUp, KeyInput.IsPressed);
						}break;
						
						case 'A': {
							ProcessKeyboardButton(&KeyboardController->LeftStickLeft, KeyInput.IsPressed);
						}break;
						
						case 'S': {
							ProcessKeyboardButton(&KeyboardController->LeftStickDown, KeyInput.IsPressed);
						}break;
						
						case 'D': {
							ProcessKeyboardButton(&KeyboardController->LeftStickRight, KeyInput.IsPressed);
						}break;
						
						case 'J': {
							ProcessKeyboardButton(&KeyboardController->AButton, KeyInput.IsPressed);
						}break;
						
						case 'K': {
							ProcessKeyboardButton(&KeyboardController->BButton, KeyInput.IsPressed);
						}break;
						
						case 'U': {
							ProcessKeyboardButton(&KeyboardController->XButton, KeyInput.IsPressed);
						}break;
						
						case 'I': {
							ProcessKeyboardButton(&KeyboardController->YButton, KeyInput.IsPressed);
						}break;
						
						case 'P': {
							if(KeyInput.IsPressed) {
								DEBUG_GlobalPause = !DEBUG_GlobalPause;
							}
						}break;
						
						case 'L': {
							if(KeyInput.IsPressed) {
								if(Win32State->PlayingIndex == 0) {
									if(Win32State->RecordingIndex == 0) {
										Win32BeginRecordInput(Win32State, 1);
									}else {
										Win32EndRecordInput(Win32State);
										Win32BeginInputPlayback(Win32State, 1);
									}
								}else {
									Win32EndInputPlayback(Win32State);
									ClearInput(Input);
								}
							}
						}break;
						
						case VK_UP: {
							ProcessKeyboardButton(&KeyboardController->DpadUp, KeyInput.IsPressed);
						}break;
						
						case VK_LEFT: {
							ProcessKeyboardButton(&KeyboardController->DpadLeft, KeyInput.IsPressed);
						}break;
						
						case VK_DOWN: {
							ProcessKeyboardButton(&KeyboardController->DpadDown, KeyInput.IsPressed);
						}break;
						
						case VK_RIGHT: {
							ProcessKeyboardButton(&KeyboardController->DpadRight, KeyInput.IsPressed);
						}break;
	
						case VK_ESCAPE: {
							if(KeyInput.IsPressed) {
								Running = false;
							}
						}break;
					}
				}
			}break;

			case WM_QUIT: {
				Running = false;
			}break;

			default: {
				TranslateMessage(&Message);
				DispatchMessage(&Message);
			}break;
		}
	}
}

#pragma endregion

#pragma region MAIN
/*
###################################################################################################
#
# MAIN
#
###################################################################################################
*/

int WINAPI WinMain(HINSTANCE Instance, HINSTANCE PrevInstance, PSTR ComandLine, int ComandShow) {
	// Class and window creation.
	WNDCLASS WindowClass = {};
	WindowClass.style = CS_HREDRAW | CS_VREDRAW | CS_OWNDC;
	WindowClass.lpfnWndProc = WindowProc;
	WindowClass.hInstance = Instance;
	WindowClass.lpszClassName = "HandmadeHeroWindowClass";

	if(!RegisterClass(&WindowClass)) {
		// Class not initialized, ERROR CATCH.
	}
	
	HWND HandmadeHeroWindow = CreateWindowEx(0, WindowClass.lpszClassName, "Handmade Hero", WS_OVERLAPPEDWINDOW | WS_VISIBLE | WS_SIZEBOX, 0, 0, 1120, 630, 0, 0, Instance, 0);

	if(HandmadeHeroWindow) {
		Running = true;
	}else {
		// Window not created, ERROR CATCH.
		return 0;
	}
	
	HDC DeviceContext = GetDC(HandmadeHeroWindow); // IMPORTANT: If CS_OWNDC is not specified on WindowClass.style, the device context must be get and release on demand.
	
	l_string EXEFilePath = {};
	DWORD EXEFilePathStringSize = GetModuleFileName(0, EXEFilePath, sizeof(EXEFilePath));
	l_string EXEFolderPath = {};
	l_string EXEFileName = {};
	DissectFullPath(EXEFilePath, EXEFolderPath, EXEFileName);
	
	l_string GameCodeDLLFilePath = {};
	l_string GameCodeDLLFileName = "handmade_hero.dll";
	l_string GameCodeTempDLLFilePath = {};
	l_string GameCodeTempDLLFileName = "handmade_hero_temp.dll";
	ConcatString(EXEFolderPath, GameCodeDLLFileName, GameCodeDLLFilePath);
	ConcatString(EXEFolderPath, GameCodeTempDLLFileName, GameCodeTempDLLFilePath);
	
	// Load the game.
	win32_game_code Game = LoadGameCode(GameCodeDLLFilePath, GameCodeTempDLLFilePath);

	// Performance counter.
	LARGE_INTEGER PerformanceFrequency;
	QueryPerformanceFrequency(&PerformanceFrequency);
	CountFrequency = PerformanceFrequency.QuadPart;
	LARGE_INTEGER LastCount = GetSystemTimeStamp();
	int32 DisplayRefreshRate = 120;
	int32 Win32RefreshRate = GetDeviceCaps(DeviceContext, VREFRESH);
	if(Win32RefreshRate) {
		DisplayRefreshRate = Win32RefreshRate;
	}
	rat32 GameRefreshRate = (DisplayRefreshRate / 2.0f);
	rat32 TargetMSPerFrame = 1000.0f / GameRefreshRate;
	
	nat64 LastCycleCount = __rdtsc();
	// "CycleCount" refers to exact CPU cycles, while performance count is more about real time.
	
	// Setting the CPU scheduler granularity to 1ms.
	nat32 TargetSchedulerGranularity = 1;
	bool32 SleepIsPrecise = (timeBeginPeriod(TargetSchedulerGranularity) == TIMERR_NOERROR);
	
	// Memory setup.
	win32_state Win32State = {};
	LPVOID BaseAddress = (LPVOID)(2 TB); // TODO: Remove on final build.
	game_memory GameMemory = {};
	GameMemory.PermanentSize = 64 MB;
	GameMemory.VolatileSize = 512 MB;
	Win32State.TotalSize = GameMemory.PermanentSize + GameMemory.VolatileSize;
	Win32State.GameMemoryBlock = VirtualAlloc(BaseAddress, Win32State.TotalSize, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE); // TODO: Make use of large paging if possible?
	GameMemory.PermanentPtr = Win32State.GameMemoryBlock;
	GameMemory.VolatilePtr = ((nat8 *)GameMemory.PermanentPtr + GameMemory.PermanentSize);
	
	GameMemory.SecondsElapsedForFrame = TargetMSPerFrame / 1000.0f;
	
	GameMemory.DEBUG_ReadFile = DEBUG_ReadFile;
	GameMemory.DEBUG_WriteFile = DEBUG_WriteFile;
	GameMemory.DEBUG_FreeFileMemory = DEBUG_FreeFileMemory;
	
	// Replay setup.
	for(int ReplayIndex = 1; ReplayIndex < ArrayCount(Win32State.ReplayBuffers); ReplayIndex++) {
		win32_replay_buffer *ReplayBuffer = &Win32State.ReplayBuffers[ReplayIndex];
		Win32SetInputRecordFileName(ReplayBuffer, ReplayIndex, false);
		ReplayBuffer->FileHandle = CreateFile(ReplayBuffer->InputRecordFileName, GENERIC_READ | GENERIC_WRITE, 0, 0, CREATE_ALWAYS, 0, 0);
		
		LARGE_INTEGER MaxSize;
		MaxSize.QuadPart = Win32State.TotalSize;
		ReplayBuffer->FileMap = CreateFileMapping(ReplayBuffer->FileHandle, 0, PAGE_READWRITE, MaxSize.HighPart, MaxSize.LowPart, 0);
		
		ReplayBuffer->MemoryBlock = MapViewOfFile(ReplayBuffer->FileMap, FILE_MAP_ALL_ACCESS, 0, 0, Win32State.TotalSize);
		if(!ReplayBuffer->MemoryBlock) {
			// ERROR CATCH!
		}
	}
	
	Win32State.InputRecordFileName = "InputRecord.out"; // TODO: Find a way to conform string of chars within the array types.
	
	// Render setup.
	ResizeDIBSection(&GlobalBackbuffer, 960, 540);
	ShowWindow(HandmadeHeroWindow, ComandShow);

	// Sound setup.
	sound_output_config SoundConfig = {};
	SoundConfig.SamplePerSeconds = 48000;
	SoundConfig.BytesPerSample = sizeof(int16) * 2;
	SoundConfig.BytesPerSeconds = SoundConfig.SamplePerSeconds * SoundConfig.BytesPerSample; // 192000 bytes
	SoundConfig.BufferSeconds = 1;
	SoundConfig.BufferSize = SoundConfig.BytesPerSeconds * SoundConfig.BufferSeconds;
	SoundConfig.SafetyMargin = (nat32)(((rat32)(SoundConfig.BytesPerSeconds) / GameRefreshRate) * 2.0f); // TODO: Compute what the actual safety margin is, that is the lowest reasonable value in which sound and frame jitter.
	SoundConfig.SampleCount = SoundConfig.BufferSize / SoundConfig.BytesPerSample; // This should be 48000 samples
	SoundConfig.ChunkSize = SoundConfig.BytesPerSeconds / 20;
	SoundConfig.ChunkCount = SoundConfig.BufferSize / SoundConfig.ChunkSize;
	SoundConfig.ChunkIndex = 0;
	SoundConfig.LastChunk = 0;
	SoundConfig.RunningSampleIndex = 0;
	SoundConfig.SoundIsPlaying = false;
	DWORD SoundBytesPerFrame = (DWORD)((rat32)(SoundConfig.BytesPerSeconds) / GameRefreshRate);
	bool32 ValidSound = false;

	int16 *SoundBufferPointer = (int16 *)VirtualAlloc(NULL, SoundConfig.BufferSize, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);

	LoadSoundLib(HandmadeHeroWindow, SoundConfig.BufferSize, SoundConfig.SamplePerSeconds);
	ClearSoundBuffer(&SoundConfig);

	// Input setup.
	LoadXInputLib();

	game_keyboard_state KeyInput = {};
	
	NOTEST_gamepad_input NOTEST_Input[2] = {0, 0};
	NOTEST_gamepad_input *NOTEST_NewInput = &NOTEST_Input[0];
	NOTEST_gamepad_input *NOTEST_OldInput = &NOTEST_Input[1];
	
	// Allocation safety check (perhaps put memory allocation here?).
	if(SoundBufferPointer && GameMemory.PermanentPtr && GameMemory.VolatilePtr) {
		Running = true;
	}else {
		// TODO: ERROR CATCH?
	}
	
	PH_thread_context Thread = {};
	
	int DEBUG_MarkerIndex = 0;
	DEBUG_sound_cursor_markers DEBUG_LastSCMarkers[30] = {};
	
	#pragma region RUNNING
	// While loop controled by a bool to keep the program running, because `PeekMessage` gets outta the loop when there are no messages.
	while(Running) {
		
		FILETIME NewFileTime = GetFileWriteTime(GameCodeDLLFilePath);
		if(CompareFileTime(&Game.LastWriteTime, &NewFileTime)) {
			UnloadGameCode(&Game);
			Game = LoadGameCode(GameCodeDLLFilePath, GameCodeTempDLLFilePath);
		}
		
		NOTEST_gamepad_controller_input *NewKeyboardController = &NOTEST_NewInput->NOTEST_GamepadController[0];
		NOTEST_gamepad_controller_input *OldKeyboardController = &NOTEST_OldInput->NOTEST_GamepadController[0];
		*NewKeyboardController = {};
		NewKeyboardController->IsConnected = true;
		for(int32 ButtonIndex = 0; ButtonIndex < ArrayCount(NewKeyboardController->GamepadButton); ButtonIndex++) {
			NewKeyboardController->GamepadButton[ButtonIndex].EndedDown = OldKeyboardController->GamepadButton[ButtonIndex].EndedDown;
		}
		
		WindowMsg(KeyInput, NOTEST_NewInput, &Win32State);
		
		// TODO: Make a more robust mouse support.
		POINT MousePos = {};
		GetCursorPos(&MousePos);
		ScreenToClient(HandmadeHeroWindow, &MousePos);
		NOTEST_NewInput->MouseX = MousePos.x;
		NOTEST_NewInput->MouseY = MousePos.y;
		ProcessKeyboardButton(&NOTEST_NewInput->MouseButtons[0], (GetKeyState(VK_LBUTTON) >> 15) & 1);
		ProcessKeyboardButton(&NOTEST_NewInput->MouseButtons[1], (GetKeyState(VK_RBUTTON) >> 15) & 1);
		ProcessKeyboardButton(&NOTEST_NewInput->MouseButtons[2], (GetKeyState(VK_MBUTTON) >> 15) & 1);
		ProcessKeyboardButton(&NOTEST_NewInput->MouseButtons[3], (GetKeyState(VK_XBUTTON1) >> 15) & 1);
		ProcessKeyboardButton(&NOTEST_NewInput->MouseButtons[4], (GetKeyState(VK_XBUTTON2) >> 15) & 1);
		
		nat32 MaxControllerCount = XUSER_MAX_COUNT;
		if(MaxControllerCount > ArrayCount(NOTEST_NewInput->NOTEST_GamepadController) - 1) {
			MaxControllerCount = ArrayCount(NOTEST_NewInput->NOTEST_GamepadController) - 1;
		}
		for(DWORD ControllerIndex = 0; ControllerIndex < MaxControllerCount; ControllerIndex++) {
			XINPUT_STATE NOTEST_ControllerState;
			DWORD TrueControllerIndex = ControllerIndex + 1;
			NOTEST_gamepad_controller_input *NOTEST_NewController = GetController(NOTEST_NewInput, TrueControllerIndex);
			NOTEST_gamepad_controller_input *NOTEST_OldController = GetController(NOTEST_OldInput, TrueControllerIndex);
			
			if(XInputGetState(ControllerIndex, &NOTEST_ControllerState) == ERROR_SUCCESS) {
				#pragma region UNTESTED CODE
				// Colntroller connected.
				NOTEST_NewController->IsConnected = true;
				NOTEST_NewController->NOTEST_IsAnalog = NOTEST_OldController->NOTEST_IsAnalog;
				// Controller input collection.
				XINPUT_GAMEPAD *NOTEST_GamepadState = &NOTEST_ControllerState.Gamepad;
				
				NOTEST_ProcessDigitalButton(NOTEST_GamepadState->wButtons, XINPUT_GAMEPAD_DPAD_UP, &NOTEST_OldController->DpadUp, &NOTEST_NewController->DpadUp);
				NOTEST_ProcessDigitalButton(NOTEST_GamepadState->wButtons, XINPUT_GAMEPAD_DPAD_LEFT, &NOTEST_OldController->DpadLeft, &NOTEST_NewController->DpadLeft);
				NOTEST_ProcessDigitalButton(NOTEST_GamepadState->wButtons, XINPUT_GAMEPAD_DPAD_DOWN, &NOTEST_OldController->DpadDown, &NOTEST_NewController->DpadDown);
				NOTEST_ProcessDigitalButton(NOTEST_GamepadState->wButtons, XINPUT_GAMEPAD_DPAD_RIGHT, &NOTEST_OldController->DpadRight, &NOTEST_NewController->DpadRight);
				NOTEST_ProcessDigitalButton(NOTEST_GamepadState->wButtons, XINPUT_GAMEPAD_A, &NOTEST_OldController->AButton, &NOTEST_NewController->AButton);
				NOTEST_ProcessDigitalButton(NOTEST_GamepadState->wButtons, XINPUT_GAMEPAD_B, &NOTEST_OldController->BButton, &NOTEST_NewController->BButton);
				NOTEST_ProcessDigitalButton(NOTEST_GamepadState->wButtons, XINPUT_GAMEPAD_X, &NOTEST_OldController->XButton, &NOTEST_NewController->XButton);
				NOTEST_ProcessDigitalButton(NOTEST_GamepadState->wButtons, XINPUT_GAMEPAD_Y, &NOTEST_OldController->YButton, &NOTEST_NewController->YButton);
				NOTEST_ProcessDigitalButton(NOTEST_GamepadState->wButtons, XINPUT_GAMEPAD_LEFT_SHOULDER, &NOTEST_OldController->LeftShoulder, &NOTEST_NewController->LeftShoulder);
				NOTEST_ProcessDigitalButton(NOTEST_GamepadState->wButtons, XINPUT_GAMEPAD_RIGHT_SHOULDER, &NOTEST_OldController->RightShoulder, &NOTEST_NewController->RightShoulder);
				NOTEST_ProcessDigitalButton(NOTEST_GamepadState->wButtons, XINPUT_GAMEPAD_START, &NOTEST_OldController->StartButton, &NOTEST_NewController->StartButton);
				NOTEST_ProcessDigitalButton(NOTEST_GamepadState->wButtons, XINPUT_GAMEPAD_BACK, &NOTEST_OldController->SelectButton, &NOTEST_NewController->SelectButton);
				
				NOTEST_NewController->NOTEST_IsAnalog = true;
				// TODO: Confirm round dead zone, and prepare to do a vectoring algorithm if so.
				NOTEST_NewController->NOTEST_LStickAverageX = NOTEST_ProcessAnalogicStick(NOTEST_GamepadState->sThumbLX, XINPUT_GAMEPAD_LEFT_THUMB_DEADZONE);
				NOTEST_NewController->NOTEST_LStickAverageY = NOTEST_ProcessAnalogicStick(NOTEST_GamepadState->sThumbLY, XINPUT_GAMEPAD_LEFT_THUMB_DEADZONE);
				NOTEST_NewController->NOTEST_RStickAverageX = NOTEST_ProcessAnalogicStick(NOTEST_GamepadState->sThumbRX, XINPUT_GAMEPAD_RIGHT_THUMB_DEADZONE);
				NOTEST_NewController->NOTEST_RStickAverageY = NOTEST_ProcessAnalogicStick(NOTEST_GamepadState->sThumbRY, XINPUT_GAMEPAD_RIGHT_THUMB_DEADZONE);
				
				rat32 NOTEST_StickActionThreshold = 0.6f;
				
				NOTEST_ProcessDigitalButton((NOTEST_NewController->NOTEST_LStickAverageY > NOTEST_StickActionThreshold) ? 1 : 0, 1, &NOTEST_OldController->LeftStickUp, &NOTEST_NewController->LeftStickUp);
				NOTEST_ProcessDigitalButton((NOTEST_NewController->NOTEST_LStickAverageX < -NOTEST_StickActionThreshold) ? 1 : 0, 1, &NOTEST_OldController->LeftStickLeft, &NOTEST_NewController->LeftStickLeft);
				NOTEST_ProcessDigitalButton((NOTEST_NewController->NOTEST_LStickAverageY < -NOTEST_StickActionThreshold) ? 1 : 0, 1, &NOTEST_OldController->LeftStickDown, &NOTEST_NewController->LeftStickDown);
				NOTEST_ProcessDigitalButton((NOTEST_NewController->NOTEST_LStickAverageX > NOTEST_StickActionThreshold) ? 1 : 0, 1, &NOTEST_OldController->LeftStickRight, &NOTEST_NewController->LeftStickRight);
				
				/*
				NOTE: Casey has a strat for the systematic design of the game.
				DPad and analogic stick relates to the same thing, so DPad should deactivate the analogic state and let a smoothing algorithm to be performed. So the analogic state should not be active until the analogic is in use.
				The problem the consideration for purely control gameplay, with Casey passing actions, but i pass buttons instead.
				*/
				#pragma endregion
			}else {
				// Controller not connected or error.
				NOTEST_NewController->IsConnected = false;
			}
		}
		
		if(!DEBUG_GlobalPause) {
		bitmap_buffer GameBuffer = {};
		GameBuffer.Memory = GlobalBackbuffer.Memory;
		GameBuffer.Width = GlobalBackbuffer.Width;
		GameBuffer.Height = GlobalBackbuffer.Height;
		GameBuffer.BytePerPixel = GlobalBackbuffer.BytePerPixel;
		GameBuffer.Pitch = GlobalBackbuffer.Pitch;
		
		if(Win32State.RecordingIndex) {
			Win32RecordInput(&Win32State, NOTEST_NewInput);
		}
		if(Win32State.PlayingIndex) {
			Win32PlaybackInput(&Win32State, NOTEST_NewInput);
		}
		
		Game.Update(&Thread, &GameMemory, &GameBuffer, &KeyInput, NOTEST_NewInput);
		
		/* NOTE:
		SOUND BUFFER PLAN:
		- Get the cursors position.
		- From the play cursor, estimate where the frame flip will happen relative to the sound buffer.
		- The frame flip margin is a safety value before the actual frame flip, that value is a estimative of how much the audio varies relative to the game loop.
		- Compare the write cursor with the margin.
		- If the write cursor is before the margin:
			- Calculate the target cursor to be on the next margin.
			- Write from the write cursor up to the target cursor.
		- If the write cursor is after the margin:
			- Calculate the target cursor to be one frame worth of samples ahead from the write cursor, plus the safety margin.
			- Write from the write cursor up to the target cursor.
		*/
		
		DWORD SoundPlayCursor = 0;
		DWORD SoundWriteCursor = 0;
		DWORD WriteRegionOffset = 0;
		DWORD WriteRegionLength = 0;
		LARGE_INTEGER TimeStampUpToAudio = GetSystemTimeStamp();
		HRESULT GetBufferPositionResult = GlobalSecondarySoundBuffer->GetCurrentPosition(&SoundPlayCursor, &SoundWriteCursor);
		if(GetBufferPositionResult == DS_OK) {
			// Calculate WriteRegionOffset.
			if(!ValidSound) {
				SoundConfig.RunningSampleIndex = SoundWriteCursor / SoundConfig.BytesPerSample;
				ValidSound = true;
			}
			WriteRegionOffset = (SoundConfig.RunningSampleIndex * SoundConfig.BytesPerSample) % SoundConfig.BufferSize;
			
			// Calculate latency.
			rat32 TimeElapsedUpToAudio = GetMilisecondsElapsed(LastCount, TimeStampUpToAudio);
			rat32 TimeRemainingForThisFrame = TargetMSPerFrame - TimeElapsedUpToAudio;
			DWORD SoundBytesRemainingForThisFrame = (DWORD)((TimeRemainingForThisFrame / TargetMSPerFrame) * (rat32)(SoundBytesPerFrame));
			DWORD FrameBoundaryTarget = SoundPlayCursor + SoundBytesRemainingForThisFrame;
			DWORD UnwrappedWriteCursor = SoundWriteCursor;
			if(UnwrappedWriteCursor < SoundPlayCursor) {
				UnwrappedWriteCursor += SoundConfig.BufferSize;
			}
			bool32 SoundHasLowLatency = (UnwrappedWriteCursor < FrameBoundaryTarget);
			
			// Calculate TargetCursor.
			nat32 TargetCursor = 0;
			if(SoundHasLowLatency) {
				// Frame synced audio.
				TargetCursor = FrameBoundaryTarget + SoundBytesPerFrame;
			}else {
				// Output sound ASAP.
				TargetCursor = SoundWriteCursor + SoundBytesPerFrame + SoundConfig.SafetyMargin;
			}
			TargetCursor = TargetCursor % SoundConfig.BufferSize;
			
			// Calculate WriteRegionLength.
			if(WriteRegionOffset > TargetCursor) {
				WriteRegionLength = (SoundConfig.BufferSize - WriteRegionOffset) + TargetCursor;
			}else {
				WriteRegionLength = TargetCursor - WriteRegionOffset;
			}
			
			// DEBUG DRAWING SOUND MARKERS
			DEBUG_LastSCMarkers[DEBUG_MarkerIndex].DEBUG_OutputPlayCursor = SoundPlayCursor;
			DEBUG_LastSCMarkers[DEBUG_MarkerIndex].DEBUG_OutputWriteCursor = SoundWriteCursor;
			DEBUG_LastSCMarkers[DEBUG_MarkerIndex].DEBUG_OffsetLocked = WriteRegionOffset;
			DEBUG_LastSCMarkers[DEBUG_MarkerIndex].DEBUG_TargetCursor = TargetCursor;
			DEBUG_LastSCMarkers[DEBUG_MarkerIndex].DEBUG_FrameBoundaryTarget = FrameBoundaryTarget % SoundConfig.BufferSize;
			/*
			The frame flip prediction seems to be roughly correct, with only sometimes the flip mark being considerably before the after flip play cursor. Most of the time they are somewhat together, with the flip mark just a little bit behind, but the flip marker is never ahead the after flip play cursor.
			*/
		}else {
			ValidSound = false;
		}
		
		rat32 DEBUG_CursorDifference;
		if(SoundWriteCursor < SoundPlayCursor) {
			DEBUG_CursorDifference = (rat32)(SoundWriteCursor + SoundConfig.BufferSize) - (rat32)(SoundPlayCursor);
		}else {
			DEBUG_CursorDifference = (rat32)(SoundWriteCursor) - (rat32)(SoundPlayCursor);
		}
		rat32 DEBUG_SoundLatency = ((DEBUG_CursorDifference / (rat32)(SoundConfig.BytesPerSeconds)) * 1000.0f);
		int32 DEBUG_SampleLatency = (int32)(DEBUG_CursorDifference / (rat32)(SoundConfig.BytesPerSample));
		
		sound_buffer GameSoundBuffer = {};
		GameSoundBuffer.SamplesPerSecond = SoundConfig.SamplePerSeconds;
		GameSoundBuffer.SampleCount = WriteRegionLength / SoundConfig.BytesPerSample;
		GameSoundBuffer.SampleOut = SoundBufferPointer;
		GameSoundBuffer.LastByte = SoundBufferPointer + (int16)SoundConfig.BufferSize;
		GameSoundBuffer.SampleIndex = SoundConfig.RunningSampleIndex;
		GameSoundBuffer.ReadyToWrite = ValidSound;
		
		Game.Sound(&Thread, &GameMemory, &GameSoundBuffer);
		
		rat32 TimeComputingInMiliseconds = GetMilisecondsElapsed(LastCount, GetSystemTimeStamp());
		
		rat32 TotalTimeElapsedInMiliseconds = TimeComputingInMiliseconds;
		if(TotalTimeElapsedInMiliseconds < TargetMSPerFrame) {
			while(TotalTimeElapsedInMiliseconds < TargetMSPerFrame) {
				if(SleepIsPrecise) {
					DWORD SleepTime = (DWORD)(TargetMSPerFrame - TotalTimeElapsedInMiliseconds - 1.0f);
					if(SleepTime > 0) {
						Sleep(SleepTime);
					}
				}
				TotalTimeElapsedInMiliseconds = GetMilisecondsElapsed(LastCount, GetSystemTimeStamp());
			}
		}else {
			// FRAME MISSED!
			// ERROR CATCH!
		}
		
		LastCount = GetSystemTimeStamp();
		rat32 FPS = 1.0f / (TotalTimeElapsedInMiliseconds / 1000.0f);
		
		client_window_dimension ClientWindowDimension = GetClientWindowDimension(HandmadeHeroWindow);
		int DEBUG_CurrentMarkerIndex = DEBUG_MarkerIndex - 1; // This is wrong for the index zero.
		// DEBUG_DisplayAudioImageSync(&GlobalBackbuffer, DEBUG_LastSCMarkers, DEBUG_CurrentMarkerIndex, ArrayCount(DEBUG_LastSCMarkers), &SoundConfig);
		DisplayBuffer(DeviceContext, ClientWindowDimension.Width, ClientWindowDimension.Height, GlobalBackbuffer);
		
		// DEBUG AUDIO MARKERS
		GlobalSecondarySoundBuffer->GetCurrentPosition(&DEBUG_LastSCMarkers[DEBUG_MarkerIndex].DEBUG_FlipPlayCursor, &DEBUG_LastSCMarkers[DEBUG_MarkerIndex].DEBUG_FlipWriteCursor);
		DEBUG_MarkerIndex++;
		if(DEBUG_MarkerIndex >= ArrayCount(DEBUG_LastSCMarkers)) {
			DEBUG_MarkerIndex = 0;
		}
		Assert(DEBUG_MarkerIndex < ArrayCount(DEBUG_LastSCMarkers));
		if(ValidSound) {
			FillSoundBuffer(&SoundConfig, WriteRegionOffset, WriteRegionLength, &GameSoundBuffer);
		}
		
		if(!SoundConfig.SoundIsPlaying) {
			GlobalSecondarySoundBuffer->Play(0, 0, DSBPLAY_LOOPING);
			SoundConfig.SoundIsPlaying = true;
		}
		
		NOTEST_gamepad_input *Temp = NOTEST_NewInput;
		NOTEST_NewInput = NOTEST_OldInput;
		NOTEST_OldInput = Temp;
		
		// END PROCESS ########################################################################################
		
		// Performance counting and display.
		
		nat64 EndCycleCount = __rdtsc();
		nat64 CyclesPassed = EndCycleCount - LastCycleCount;
		rat32 MegaCyclesPerFrame = (rat32)(CyclesPassed) / (1000.0f * 1000.0f);
		LastCycleCount = EndCycleCount;
		}
	}
	#pragma endregion
	timeEndPeriod(TargetSchedulerGranularity);
	return 0;
}
#pragma endregion