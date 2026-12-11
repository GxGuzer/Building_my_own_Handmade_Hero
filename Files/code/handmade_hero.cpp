#include "handmade.h"

static inline int32 Rat32_Round_Int32(rat32 Rat32) {
	return (int32)(Rat32 + 0.5f);
}

static inline int32 Rat32_Round_Nat32(rat32 Rat32) {
	return (nat32)(Rat32 + 0.5f);
}

static inline nat32 PackColor(color Color) {
	Assert(Color.Red >= 0.0f && Color.Red <= 1.0f); // NOTE: Clip the maximum or modulate?
	Assert(Color.Green >= 0.0f && Color.Green <= 1.0f);
	Assert(Color.Blue >= 0.0f && Color.Blue <= 1.0f);
	nat32 ColorPack = ((Rat32_Round_Int32(Color.Red * 255.0f) << 16) | (Rat32_Round_Int32(Color.Green * 255.0f) << 8) | Rat32_Round_Int32(Color.Blue * 255.0f));
	return ColorPack;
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

void DrawRectangle(bitmap_buffer *Buffer, rat32 XCoord, rat32 YCoord, rat32 Width, rat32 Height, color Color) {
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
	
	nat32 ColorPack = PackColor(Color);
	
	nat8 *Row = (nat8 *)(Buffer->Memory) + (YMin * Buffer->Pitch);
	for(int32 Y = YMin; Y < YMax; Y++) {
		nat32 *Pixel = (nat32 *)(Row) + XMin;
		for(int32 X = XMin; X < XMax; X++) {
			*Pixel = ColorPack;
			Pixel++;
		}
		Row += Buffer->Pitch;
	}
}

inline tile_map *GetTileMap(world *World, int32 MapIndexX, int32 MapIndexY) {
	if(MapIndexX >= 0 && MapIndexX < World->Columns && MapIndexY >= 0 && MapIndexY < World->Rows) {
		return &World->TileMaps[MapIndexY * World->Columns + MapIndexX];
	}
	return 0;
}

inline nat32 GetTileValue(tile_map *TileMap, int32 Column, int32 Row) {
	return (TileMap->Tiles[Row * TileMap->Columns + Column]);
}

static bool32 CheckTilePoint(tile_map *TileMap, rat32 X, rat32 Y) {
	bool32 ValidPoint = false;
	
	int32 TileColumnIndex = (int32)((X - TileMap->LeftOffset) / TileMap->Width);
	int32 TileRowIndex = (int32)((Y - TileMap->TopOffset) / TileMap->Height);
	if(TileColumnIndex >= 0 && TileColumnIndex < TileMap->Columns && TileRowIndex >= 0 && TileRowIndex < TileMap->Rows) {
		ValidPoint = (GetTileValue(TileMap, TileColumnIndex, TileRowIndex) == 0);
	}
	return ValidPoint;
}

static bool32 CheckWorldPoint(world *World, int32 TileMapX, int32 TileMapY, rat32 X, rat32 Y) {
	bool32 ValidPoint = false;
	tile_map *TileMap = GetTileMap(World, TileMapX, TileMapY);
	if(TileMap) {
		ValidPoint = CheckTilePoint(TileMap, X, Y);
	}
	return ValidPoint;
}

extern "C" void GameUpdate(PH_thread_context *Thread, game_memory *Memory, bitmap_buffer *Buffer, game_keyboard_state *KeyState, NOTEST_gamepad_input *Input) {
	Assert(sizeof(game_state) <= Memory->PermanentSize);
	Assert((&Input->NOTEST_GamepadController[0].Terminator - &Input->NOTEST_GamepadController[0].GamepadButton[0]) == ArrayCount(Input->NOTEST_GamepadController[0].GamepadButton));
	
	#define TILE_COLUMNS 17
	#define TILE_ROWS 9
	
	nat32 Tiles00[TILE_ROWS][TILE_COLUMNS] = {
		{1, 1, 1, 1,  1, 1, 1, 1,  1,  1, 1, 1, 1,  1, 1, 1, 1},
		{1, 0, 0, 0,  0, 0, 0, 0,  0,  0, 0, 0, 0,  0, 0, 0, 1},
		{1, 0, 1, 0,  0, 1, 0, 0,  1,  0, 0, 0, 0,  0, 0, 0, 1},
		{1, 0, 1, 0,  0, 1, 0, 0,  0,  0, 0, 0, 0,  0, 0, 0, 1},
		{1, 0, 1, 1,  1, 1, 0, 0,  1,  0, 0, 0, 0,  0, 0, 0, 0},
		{1, 0, 1, 0,  0, 1, 0, 0,  1,  0, 0, 0, 0,  0, 0, 0, 1},
		{1, 0, 1, 0,  0, 1, 0, 0,  1,  0, 0, 0, 0,  0, 0, 0, 1},
		{1, 0, 0, 0,  0, 0, 0, 0,  0,  0, 0, 0, 0,  0, 0, 0, 1},
		{1, 1, 1, 1,  1, 1, 1, 1,  0,  1, 1, 1, 1,  1, 1, 1, 1}
	};
	
	nat32 Tiles01[TILE_ROWS][TILE_COLUMNS] = {
		{1, 1, 1, 1,  1, 1, 1, 1,  1,  1, 1, 1, 1,  1, 1, 1, 1},
		{1, 0, 0, 0,  0, 0, 0, 0,  0,  0, 0, 0, 0,  0, 0, 0, 1},
		{1, 0, 0, 1,  1, 0, 0, 0,  1,  0, 0, 0, 0,  0, 0, 0, 1},
		{1, 0, 1, 0,  0, 1, 0, 0,  0,  0, 0, 0, 0,  0, 0, 0, 1},
		{0, 0, 1, 0,  0, 1, 0, 0,  1,  0, 0, 0, 0,  0, 0, 0, 1},
		{1, 0, 1, 0,  0, 1, 0, 0,  1,  0, 0, 0, 0,  0, 0, 0, 1},
		{1, 0, 0, 1,  1, 0, 0, 0,  1,  0, 0, 0, 0,  0, 0, 0, 1},
		{1, 0, 0, 0,  0, 0, 0, 0,  0,  0, 0, 0, 0,  0, 0, 0, 1},
		{1, 1, 1, 1,  1, 1, 1, 1,  0,  1, 1, 1, 1,  1, 1, 1, 1}
	};
	
	nat32 Tiles10[TILE_ROWS][TILE_COLUMNS] = {
		{1, 1, 1, 1,  1, 1, 1, 1,  0,  1, 1, 1, 1,  1, 1, 1, 1},
		{1, 0, 0, 0,  0, 0, 0, 0,  0,  0, 0, 0, 0,  0, 0, 0, 1},
		{1, 0, 0, 1,  1, 0, 0, 0,  1,  0, 0, 0, 0,  0, 0, 0, 1},
		{1, 0, 1, 0,  0, 1, 0, 0,  0,  0, 0, 0, 0,  0, 0, 0, 1},
		{1, 0, 1, 0,  0, 1, 0, 0,  1,  0, 0, 0, 0,  0, 0, 0, 0},
		{1, 0, 1, 0,  0, 1, 0, 0,  1,  0, 0, 0, 0,  0, 0, 0, 1},
		{1, 0, 0, 1,  1, 0, 0, 0,  1,  0, 0, 0, 0,  0, 0, 0, 1},
		{1, 0, 0, 0,  0, 0, 0, 0,  0,  0, 0, 0, 0,  0, 0, 0, 1},
		{1, 1, 1, 1,  1, 1, 1, 1,  1,  1, 1, 1, 1,  1, 1, 1, 1}
	};
	
	nat32 Tiles11[TILE_ROWS][TILE_COLUMNS] = {
		{1, 1, 1, 1,  1, 1, 1, 1,  0,  1, 1, 1, 1,  1, 1, 1, 1},
		{1, 0, 0, 0,  0, 0, 0, 0,  0,  0, 0, 0, 0,  0, 0, 0, 1},
		{1, 0, 0, 1,  1, 0, 0, 0,  1,  0, 0, 0, 0,  0, 0, 0, 1},
		{1, 0, 1, 0,  0, 1, 0, 0,  0,  0, 0, 0, 0,  0, 0, 0, 1},
		{0, 0, 1, 0,  0, 1, 0, 0,  1,  0, 0, 0, 0,  0, 0, 0, 1},
		{1, 0, 1, 0,  0, 1, 0, 0,  1,  0, 0, 0, 0,  0, 0, 0, 1},
		{1, 0, 0, 1,  1, 0, 0, 0,  1,  0, 0, 0, 0,  0, 0, 0, 1},
		{1, 0, 0, 0,  0, 0, 0, 0,  0,  0, 0, 0, 0,  0, 0, 0, 1},
		{1, 1, 1, 1,  1, 1, 1, 1,  1,  1, 1, 1, 1,  1, 1, 1, 1}
	};
	
	tile_map TileMaps[2][2] = {};
	TileMaps[0][0].Columns = TILE_COLUMNS;
	TileMaps[0][0].Rows = TILE_ROWS;
	TileMaps[0][0].Tiles = (nat32 *)(Tiles00);
	TileMaps[0][0].LeftOffset = -30.0f;
	TileMaps[0][0].TopOffset = 0.0f;
	TileMaps[0][0].Width = 60.0f;
	TileMaps[0][0].Height = 60.0f;
	
	TileMaps[0][1] = TileMaps[0][0];
	TileMaps[0][1].Tiles = (nat32 *)(Tiles01);
	
	TileMaps[1][0] = TileMaps[0][0];
	TileMaps[1][0].Tiles = (nat32 *)(Tiles10);
	
	TileMaps[1][1] = TileMaps[0][0];
	TileMaps[1][1].Tiles = (nat32 *)(Tiles11);
	
	world World = {};
	World.Columns = 2;
	World.Rows = 2;
	World.TileMaps = (tile_map *)(TileMaps);
	
	tile_map *CurrentTileMap = GetTileMap(&World, 0, 0);
	Assert(CurrentTileMap);
	
	rat32 PlayerWidth = CurrentTileMap->Width * 0.75f;
	rat32 PlayerHeight = CurrentTileMap->Height * 0.75f;
	
	game_state *State = (game_state *)Memory->PermanentPtr;
	if(!Memory->Initialized) {
		State->PlayerX = (CurrentTileMap->Width * 1.125f) + CurrentTileMap->LeftOffset;
		State->PlayerY = (CurrentTileMap->Height * 1.125f) + CurrentTileMap->TopOffset;
		Memory->Initialized = true;
	}
	
	/* BASIC PIXEL COLLISION CHECKER (it only works in pixels/frame speeds)
	int32 PlayerCurrentLeftColumnIndex = (int32)((State->PlayerX - TileLeftOffset) / TileWidth);
	int32 PlayerCurrentRightColumnIndex = (int32)((State->PlayerX + PlayerWidth - TileLeftOffset) / TileWidth);
	int32 PlayerCurrentTopRowIndex = (int32)((State->PlayerY - TileTopOffset) / TileHeight);
	int32 PlayerCurrentBottomRowIndex = (int32)((State->PlayerY + PlayerHeight - TileTopOffset) / TileHeight);
	
	int32 PlayerColumnIndexToTheLeft = PlayerCurrentLeftColumnIndex - 1;
	int32 PlayerColumnIndexToTheRight = PlayerCurrentRightColumnIndex + 1;
	int32 PlayerRowIndexUpwards = PlayerCurrentTopRowIndex - 1;
	int32 PlayerRowIndexDownwards = PlayerCurrentBottomRowIndex + 1;
	
	bool32 CanGoLeft = false;
	if(PlayerColumnIndexToTheLeft >= 0 && PlayerColumnIndexToTheLeft < ArrayCount(TileMap[0])) {
		if(TileMap[PlayerCurrentTopRowIndex][PlayerColumnIndexToTheLeft] == 1 || TileMap[PlayerCurrentBottomRowIndex][PlayerColumnIndexToTheLeft] == 1) {
			rat32 TileColumnX = (PlayerColumnIndexToTheLeft * TileWidth) + TileHeight + TileLeftOffset;
			if((State->PlayerX - 1) > TileColumnX) {
				CanGoLeft = true;
			}
		}else {
			CanGoLeft = true;
		}
	}
	
	bool32 CanGoRight = false;
	if(PlayerColumnIndexToTheRight >= 0 && PlayerColumnIndexToTheRight < ArrayCount(TileMap[0])) {
		if(TileMap[PlayerCurrentTopRowIndex][PlayerColumnIndexToTheRight] == 1 || TileMap[PlayerCurrentBottomRowIndex][PlayerColumnIndexToTheRight] == 1) {
			rat32 TileColumnX = (PlayerColumnIndexToTheRight * TileWidth) + TileLeftOffset;
			if((State->PlayerX + PlayerWidth + 1) < TileColumnX) {
				CanGoRight = true;
			}
		}else {
			CanGoRight = true;
		}
	}
	
	bool32 CanGoUp = false;
	if(PlayerRowIndexUpwards >= 0 && PlayerRowIndexUpwards < ArrayCount(TileMap)) {
		if(TileMap[PlayerRowIndexUpwards][PlayerCurrentLeftColumnIndex] == 1 || TileMap[PlayerRowIndexUpwards][PlayerCurrentRightColumnIndex] == 1) {
			rat32 TileRowY = (PlayerRowIndexUpwards * TileHeight) + TileHeight + TileTopOffset;
			if((State->PlayerY - 1) > TileRowY) {
				CanGoUp = true;
			}
		}else {
			CanGoUp = true;
		}
	}
	
	bool32 CanGoDown = false;
	if(PlayerRowIndexDownwards >= 0 && PlayerRowIndexDownwards < ArrayCount(TileMap)) {
		if(TileMap[PlayerRowIndexDownwards][PlayerCurrentLeftColumnIndex] == 1 || TileMap[PlayerRowIndexDownwards][PlayerCurrentRightColumnIndex] == 1) {
			rat32 TileRowY = (PlayerRowIndexDownwards * TileWidth) + TileTopOffset;
			if((State->PlayerY + PlayerHeight + 1) < TileRowY) {
				CanGoDown = true;
			}
		}else {
			CanGoDown = true;
		}
	}
	*/
	
	for(int32 ControllerIndex = 0; ControllerIndex < ArrayCount(Input->NOTEST_GamepadController); ControllerIndex++) {
		NOTEST_gamepad_controller_input *CurrentController = GetController(Input, ControllerIndex);
		bool32 Up = CurrentController->LeftStickUp.EndedDown;
		bool32 Left = CurrentController->LeftStickLeft.EndedDown;
		bool32 Down = CurrentController->LeftStickDown.EndedDown;
		bool32 Right = CurrentController->LeftStickRight.EndedDown;
		
		if(CurrentController->NOTEST_IsAnalog) {
			// Analog tuning.
		}else {
			// Digital tuning.
			rat32 PlayerSpeed = 64.0f;
			rat32 PlayerDirX = 0.0f;
			rat32 PlayerDirY = 0.0f;
			if(Left) {
				PlayerDirX -= PlayerSpeed * Memory->SecondsElapsedForFrame;
			}
			if(Right) {
				PlayerDirX += PlayerSpeed * Memory->SecondsElapsedForFrame;
			}
			if(Up) {
				PlayerDirY -= PlayerSpeed * Memory->SecondsElapsedForFrame;
			}
			if(Down) {
				PlayerDirY += PlayerSpeed * Memory->SecondsElapsedForFrame;
			}
			// TODO: Fix diagonal speed up with vectors.
			rat32 NewPlayerX = State->PlayerX + PlayerDirX;
			rat32 NewPlayerY = State->PlayerY + PlayerDirY;
			
			if(CheckTilePoint(CurrentTileMap, NewPlayerX, NewPlayerY) && CheckTilePoint(CurrentTileMap, NewPlayerX + PlayerWidth, NewPlayerY) && CheckTilePoint(CurrentTileMap, NewPlayerX, NewPlayerY + PlayerHeight) && CheckTilePoint(CurrentTileMap, NewPlayerX + PlayerWidth, NewPlayerY + PlayerHeight)) {
				State->PlayerX = NewPlayerX;
				State->PlayerY = NewPlayerY;
			}
		}
	}
	
	color White = {1.0f, 1.0f, 1.0f};
	color MidGrey = {0.5f, 0.5f, 0.5f};
	color Black = {0.0f, 0.0f, 0.0f};
	color FullRed = {1.0f, 0.0f, 0.0f};
	color FullGreen = {0.0f, 1.0f, 0.0f};
	color FullBlue = {0.0f, 0.0f, 1.0f};
	
	DrawRectangle(Buffer, 0.0f, 0.0f, (rat32)(Buffer->Width), (rat32)(Buffer->Height), MidGrey);
	
	for(int32 Row = 0; Row < CurrentTileMap->Rows; Row++) {
		for(int32 Column = 0; Column < CurrentTileMap->Columns; Column++) {
			nat32 TileValue = GetTileValue(CurrentTileMap, Column, Row);
			rat32 X = (CurrentTileMap->Width * Column) + CurrentTileMap->LeftOffset;
			rat32 Y = (CurrentTileMap->Height * Row) + CurrentTileMap->TopOffset;
			DrawRectangle(Buffer, X, Y, CurrentTileMap->Width, CurrentTileMap->Height, (TileValue == 1) ? White : MidGrey);
		}
	}
	DrawRectangle(Buffer, State->PlayerX, State->PlayerY, PlayerWidth, PlayerHeight, FullBlue);
}

extern "C" void GameSoundOutput(PH_thread_context *Thread, game_memory *Memory, sound_buffer *Buffer) {
	game_state *State = (game_state *)Memory->PermanentPtr;
	rat32 temp = 0;
	SineOutput(Buffer, State->Sound.ToneHertz, State->Sound.ToneVolume, &temp);
}