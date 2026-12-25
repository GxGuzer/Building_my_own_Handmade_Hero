#include "handmade.h"
#include "handmade_math.h"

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

inline tile_map *GetTileMap(world *World, int32 TileMapX, int32 TileMapY) {
	if(TileMapX >= 0 && TileMapX < World->WorldColumns && TileMapY >= 0 && TileMapY < World->WorldRows) {
		tile_map *TileMap = &World->TileMaps[TileMapY * World->WorldColumns + TileMapX];
		return TileMap;
	}
	return 0;
}

inline nat32 GetTileValue(world *World, tile_map *TileMap, int32 Column, int32 Row) {
	Assert(TileMap);
	Assert(Column >= 0 && Column < World->TileColumns && Row >= 0 && Row < World->TileRows);
	nat32 TileValue = TileMap->Tiles[Row * World->TileColumns + Column];
	return TileValue;
}

inline bool32 CheckTilePoint(world *World, tile_map *TileMap, int32 Column, int32 Row) {
	bool32 ValidPoint = false;
	
	if(Column >= 0 && Column < World->TileColumns && Row >= 0 && Row < World->TileRows) {
		ValidPoint = (GetTileValue(World, TileMap, Column, Row) == 0);
	}
	return ValidPoint;
}

inline tile_relative_pos GetTileRelativePos(world *World, map_relative_pos MapRelativePos) {
	tile_relative_pos TileRelativePos = {};
	TileRelativePos.TileMapX = MapRelativePos.TileMapX;
	TileRelativePos.TileMapY = MapRelativePos.TileMapY;
	rat32 XPosInMap = MapRelativePos.X - World->ViewLeftOffset;
	rat32 YPosInMap = MapRelativePos.Y - World->ViewTopOffset;
	TileRelativePos.TileX = Rat32_Floor_Int32(XPosInMap / World->PH_TileSideInPixels);
	TileRelativePos.TileY = Rat32_Floor_Int32(YPosInMap / World->PH_TileSideInPixels);
	TileRelativePos.X = XPosInMap - (TileRelativePos.TileX * World->PH_TileSideInPixels);
	TileRelativePos.Y = YPosInMap - (TileRelativePos.TileY * World->PH_TileSideInPixels);
	Assert(TileRelativePos.X >= 0.0f && TileRelativePos.X < World->PH_TileSideInPixels);
	Assert(TileRelativePos.Y >= 0.0f && TileRelativePos.Y < World->PH_TileSideInPixels);
	
	if(TileRelativePos.TileX < 0) {
		TileRelativePos.TileX = World->TileColumns + TileRelativePos.TileX;
		TileRelativePos.TileMapX--;
	}
	if(TileRelativePos.TileX >= World->TileColumns) {
		TileRelativePos.TileX = TileRelativePos.TileX - World->TileColumns;
		TileRelativePos.TileMapX++;
	}
	if(TileRelativePos.TileY < 0) {
		TileRelativePos.TileY = World->TileRows + TileRelativePos.TileY;
		TileRelativePos.TileMapY--;
	}
	if(TileRelativePos.TileY >= World->TileRows) {
		TileRelativePos.TileY = TileRelativePos.TileY - World->TileRows;
		TileRelativePos.TileMapY++;
	}
	
	return TileRelativePos;
}

static bool32 CheckWorldPoint(world *World, map_relative_pos MapRelativePos) {
	bool32 ValidPoint = false;
	
	tile_relative_pos TileRelativePos = GetTileRelativePos(World, MapRelativePos);
	tile_map *TileMap = GetTileMap(World, TileRelativePos.TileMapX, TileRelativePos.TileMapY);
	if(TileMap) {
		ValidPoint = CheckTilePoint(World, TileMap, TileRelativePos.TileX, TileRelativePos.TileY);
	}
	return ValidPoint;
}

#pragma region UPDATE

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
	
	nat32 Tiles10[TILE_ROWS][TILE_COLUMNS] = {
		{1, 1, 1, 1,  1, 1, 1, 1,  1,  1, 1, 1, 1,  1, 1, 1, 1},
		{1, 0, 0, 0,  0, 0, 0, 0,  0,  0, 0, 0, 0,  0, 0, 0, 1},
		{1, 0, 0, 1,  1, 0, 0, 0,  0,  0, 0, 0, 0,  0, 0, 0, 1},
		{1, 0, 1, 0,  0, 1, 0, 0,  0,  0, 0, 0, 0,  0, 0, 0, 1},
		{0, 0, 1, 0,  0, 1, 0, 0,  0,  0, 0, 0, 0,  0, 0, 0, 1},
		{1, 0, 1, 0,  0, 1, 0, 0,  0,  0, 0, 0, 0,  0, 0, 0, 1},
		{1, 0, 0, 1,  1, 0, 0, 0,  0,  0, 0, 0, 0,  0, 0, 0, 1},
		{1, 0, 0, 0,  0, 0, 0, 0,  0,  0, 0, 0, 0,  0, 0, 0, 1},
		{1, 1, 1, 1,  1, 1, 1, 1,  0,  1, 1, 1, 1,  1, 1, 1, 1}
	};
	
	nat32 Tiles11[TILE_ROWS][TILE_COLUMNS] = {
		{1, 1, 1, 1,  1, 1, 1, 1,  0,  1, 1, 1, 1,  1, 1, 1, 1},
		{1, 0, 0, 0,  0, 0, 0, 0,  0,  0, 0, 0, 0,  0, 0, 0, 1},
		{1, 0, 0, 0,  0, 0, 0, 0,  1,  0, 0, 0, 0,  0, 0, 0, 1},
		{1, 0, 0, 0,  0, 0, 0, 0,  0,  0, 0, 0, 0,  0, 0, 0, 1},
		{0, 0, 0, 0,  0, 0, 0, 0,  1,  0, 0, 0, 0,  0, 0, 0, 1},
		{1, 0, 0, 0,  0, 0, 0, 0,  1,  0, 0, 0, 0,  0, 0, 0, 1},
		{1, 0, 0, 0,  0, 0, 0, 0,  1,  0, 0, 0, 0,  0, 0, 0, 1},
		{1, 0, 0, 0,  0, 0, 0, 0,  0,  0, 0, 0, 0,  0, 0, 0, 1},
		{1, 1, 1, 1,  1, 1, 1, 1,  1,  1, 1, 1, 1,  1, 1, 1, 1}
	};
	
	tile_map TileMaps[2][2] = {};
	TileMaps[0][0].Tiles = (nat32 *)(Tiles00);
	TileMaps[1][0].Tiles = (nat32 *)(Tiles01);
	TileMaps[0][1].Tiles = (nat32 *)(Tiles10);
	TileMaps[1][1].Tiles = (nat32 *)(Tiles11);
	
	world World = {};
	World.WorldColumns = 2;
	World.WorldRows = 2;
	World.TileColumns = TILE_COLUMNS;
	World.TileRows = TILE_ROWS;
	World.TileSideInMeters = 1.5f;
	World.PH_TileSideInPixels = 60.0f; // TODO: Begin to use the meters units.
	World.ViewLeftOffset = World.PH_TileSideInPixels / 2;
	World.ViewTopOffset = 0.0f;
	World.TileMaps = (tile_map *)(TileMaps);
	
	rat32 PlayerWidth = World.PH_TileSideInPixels * 0.75f;
	rat32 PlayerHeight = World.PH_TileSideInPixels * 0.75f;
	
	game_state *State = (game_state *)Memory->PermanentPtr;
	if(!Memory->Initialized) {
		State->PlayerX = (World.PH_TileSideInPixels * 1.125f) + World.ViewLeftOffset;
		State->PlayerY = (World.PH_TileSideInPixels * 1.125f) + World.ViewTopOffset;
		State->TileMapX = 0;
		State->TileMapY = 0;
		Memory->Initialized = true;
	}
	
	tile_map *CurrentTileMap = GetTileMap(&World, State->TileMapX, State->TileMapY);
	Assert(CurrentTileMap);
	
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
			
			// TODO: Make up a way to check a rectangle within tile map?
			map_relative_pos PlayerUpperLeftMapPos = {};
			PlayerUpperLeftMapPos.TileMapX = State->TileMapX;
			PlayerUpperLeftMapPos.TileMapY = State->TileMapY;
			PlayerUpperLeftMapPos.X = NewPlayerX;
			PlayerUpperLeftMapPos.Y = NewPlayerY;
			map_relative_pos PlayerUpperRightMapPos = PlayerUpperLeftMapPos;
			PlayerUpperRightMapPos.X = NewPlayerX + PlayerWidth;
			PlayerUpperRightMapPos.Y = NewPlayerY;
			map_relative_pos PlayerBottomLeftMapPos = PlayerUpperLeftMapPos;
			PlayerBottomLeftMapPos.X = NewPlayerX;
			PlayerBottomLeftMapPos.Y = NewPlayerY + PlayerHeight;
			map_relative_pos PlayerBottomRightMapPos = PlayerUpperLeftMapPos;
			PlayerBottomRightMapPos.X = NewPlayerX + PlayerWidth;
			PlayerBottomRightMapPos.Y = NewPlayerY + PlayerHeight;
			
			if(CheckWorldPoint(&World, PlayerUpperLeftMapPos) && CheckWorldPoint(&World, PlayerUpperRightMapPos) && CheckWorldPoint(&World, PlayerBottomLeftMapPos) && CheckWorldPoint(&World, PlayerBottomRightMapPos)) { // TODO: Simplify these four checks into CheckWorldRect().
				tile_relative_pos NewPlayerTilePos = GetTileRelativePos(&World, PlayerUpperLeftMapPos);
				if(NewPlayerTilePos.TileMapX == 1) {
					int pause = 10;
				}
				State->TileMapX = NewPlayerTilePos.TileMapX;
				State->TileMapY = NewPlayerTilePos.TileMapY;
				State->PlayerX = NewPlayerTilePos.X + (NewPlayerTilePos.TileX * World.PH_TileSideInPixels) + World.ViewLeftOffset;
				State->PlayerY = NewPlayerTilePos.Y + (NewPlayerTilePos.TileY * World.PH_TileSideInPixels) + World.ViewTopOffset;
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
	
	for(int32 Row = 0; Row < World.TileRows; Row++) {
		for(int32 Column = 0; Column < World.TileColumns; Column++) {
			nat32 TileValue = GetTileValue(&World, CurrentTileMap, Column, Row);
			rat32 X = (World.PH_TileSideInPixels * Column) + World.ViewLeftOffset;
			rat32 Y = (World.PH_TileSideInPixels * Row) + World.ViewTopOffset;
			DrawRectangle(Buffer, X, Y, World.PH_TileSideInPixels, World.PH_TileSideInPixels, (TileValue == 1) ? White : MidGrey);
		}
	}
	DrawRectangle(Buffer, State->PlayerX, State->PlayerY, PlayerWidth, PlayerHeight, FullBlue);
}

#pragma endregion

#pragma region SOUND

extern "C" void GameSoundOutput(PH_thread_context *Thread, game_memory *Memory, sound_buffer *Buffer) {
	game_state *State = (game_state *)Memory->PermanentPtr;
	rat32 temp = 0;
	SineOutput(Buffer, State->Sound.ToneHertz, State->Sound.ToneVolume, &temp);
}

#pragma endregion