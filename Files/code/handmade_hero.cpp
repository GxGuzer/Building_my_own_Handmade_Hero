#include "handmade.h"

inline int32 Rat32_Round_Int32(rat32 Rat32) {
	return (int32)(Rat32 + 0.5f);
}

void SineOutput(sound_buffer *SoundBuffer, int32 ToneHertz, nat16 ToneVolume, rat32 *T) {
	
	int16 *SampleOut = SoundBuffer->SampleOut;
	// int32 WavePeriod = SoundBuffer->SamplesPerSecond / ToneHertz;
	
	for(int32 SampleIndex = 0; SampleIndex < SoundBuffer->SampleCount; SampleIndex++) {
		// rat32 SineValue = sinf(*T);
		int16 SampleValue = 0; // (int16)(SineValue * ToneVolume);
		*SampleOut++ = SampleValue;
		*SampleOut++ = SampleValue;
		
		/*
		*T += 2.0f*PI / (rat32)(WavePeriod);
		if(*T > 2.0f*PI) {
			*T -= 2.0f*PI;
		}
		*/
	}
}

void RenderGrad(bitmap_buffer *Buffer, int32 XOffset, int32 YOffset) {

	nat8 *Row = (nat8 *)(Buffer->Memory);
	for (int32 Y = 0; Y < Buffer->Height; Y++) {
		nat32 *Pixel = (nat32 *)(Row);
		for (int32 X = 0; X < Buffer->Width; X++) {
			
			nat8 Red = (nat8)(X + XOffset);
			nat8 Green = (nat8)(Y + YOffset);
			nat8 Blue = 0;

			*Pixel = ((Red << 16) | (Green << 8) | Blue);
			*Pixel++;

		}
		Row += Buffer->Pitch;
	}
}

void DrawRectangle(bitmap_buffer *Buffer, rat32 XCoord, rat32 YCoord, rat32 Width, rat32 Height, nat32 Color) {
	int32 XMin = Rat32_Round_Int32(XCoord);
	int32 XMax = Rat32_Round_Int32(XCoord + Width);
	int32 YMin = Rat32_Round_Int32(YCoord);
	int32 YMax = Rat32_Round_Int32(YCoord + Height);
	if(XMin > Buffer->Width || YMin > Buffer->Height || Width <= 0.0f || Height <= 0.0f) {
		return; // Unable to draw.
	}
	if(XMin < 0) {
		XMin = 0;
	}
	if(XMax > Buffer->Width) {
		XMax = Buffer->Width;
	}
	if(YMin < 0) {
		YMin = 0;
	}
	if(YMax > Buffer->Height) {
		YMax = Buffer->Height;
	}
	
	nat8 *Row = (nat8 *)(Buffer->Memory) + (YMin * Buffer->Pitch);
	for(int32 Y = YMin; Y < YMax; Y++) {
		nat32 *Pixel = (nat32 *)(Row) + XMin;
		for(int32 X = XMin; X < XMax; X++) {
			*Pixel = Color;
			Pixel++;
		}
		Row += Buffer->Pitch;
	}
}

extern "C" void GameUpdate(PH_thread_context *Thread, game_memory *Memory, bitmap_buffer *Buffer, game_keyboard_state *KeyState, NOTEST_gamepad_input *input_) {
	Assert(sizeof(game_state) <= Memory->PermanentSize);
	Assert((&input_->NOTEST_GamepadController[0].Terminator - &input_->NOTEST_GamepadController[0].GamepadButton[0]) == ArrayCount(input_->NOTEST_GamepadController[0].GamepadButton));

	game_state *State = (game_state *)Memory->PermanentPtr;
	if(!Memory->Initialized) {
		Memory->Initialized = true;
	}
	
	for(int32 ControllerIndex = 0; ControllerIndex < ArrayCount(input_->NOTEST_GamepadController); ControllerIndex++) {
		NOTEST_gamepad_controller_input *CurrentController = GetController(input_, ControllerIndex);
		
		if(CurrentController->NOTEST_IsAnalog) {
			// Analog tuning.
		}else {
			// Digital tuning.
		}
	}
	nat32 Color = 0xFFFF0000;
	DrawRectangle(Buffer, 0.0f, 0.0f, (rat32)(Buffer->Width), (rat32)(Buffer->Height), 0);
	DrawRectangle(Buffer, -10.0f, -10.0f, 20.0f, 20.0f, Color);
	DrawRectangle(Buffer, 20.0f, 20.0f, 20.0f, 20.0f, Color);
	DrawRectangle(Buffer, ((rat32)(Buffer->Width) - 10.0f), ((rat32)(Buffer->Height) - 10.0f), 20.0f, 20.0f, Color);
}

extern "C" void GameSoundOutput(PH_thread_context *Thread, game_memory *Memory, sound_buffer *Buffer) {
	game_state *State = (game_state *)Memory->PermanentPtr;
	rat32 temp = 0;
	SineOutput(Buffer, State->Sound.ToneHertz, State->Sound.ToneVolume, &temp);
}