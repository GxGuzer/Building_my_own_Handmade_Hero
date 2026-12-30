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

inline void CanonicalizeWorldPosition(world *World, world_position *WorldPosition) {
	// TODO: Protect against edge case where Offset* can be equal to TileSideInPixels, thus a movement can roll back a tile.
	
	int32 TileChangeX = Rat32_Floor_Int32(WorldPosition->OffsetX / World->TileSideInMeters);
	int32 TileChangeY = Rat32_Floor_Int32(WorldPosition->OffsetY / World->TileSideInMeters);
	WorldPosition->TileX += TileChangeX;
	WorldPosition->TileY += TileChangeY;
	WorldPosition->OffsetX -= TileChangeX * World->TileSideInMeters;
	WorldPosition->OffsetY -= TileChangeY * World->TileSideInMeters;
	
	Assert(WorldPosition->OffsetX >= 0.0f && WorldPosition->OffsetX < World->TileSideInMeters);
	Assert(WorldPosition->OffsetY >= 0.0f && WorldPosition->OffsetY < World->TileSideInMeters);
	
	if(WorldPosition->TileX < 0) {
		WorldPosition->TileX = World->TileColumns + WorldPosition->TileX;
		WorldPosition->TileMapX--;
	}
	if(WorldPosition->TileX >= World->TileColumns) {
		WorldPosition->TileX = WorldPosition->TileX - World->TileColumns;
		WorldPosition->TileMapX++;
	}
	if(WorldPosition->TileY < 0) {
		WorldPosition->TileY = World->TileRows + WorldPosition->TileY;
		WorldPosition->TileMapY--;
	}
	if(WorldPosition->TileY >= World->TileRows) {
		WorldPosition->TileY = WorldPosition->TileY - World->TileRows;
		WorldPosition->TileMapY++;
	}
}

static bool32 CheckWorldPoint(world *World, world_position WorldPoint) {
	bool32 ValidPoint = false;
	
	tile_map *TileMap = GetTileMap(World, WorldPoint.TileMapX, WorldPoint.TileMapY);
	if(TileMap) {
		ValidPoint = CheckTilePoint(World, TileMap, WorldPoint.TileX, WorldPoint.TileY);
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
	World.TileSideInMeters = 1.6f;
	World.TileSideInPixels = 60.0f; // TODO: Begin to use the meters units.
	World.PixelsPerMeter = (rat32)(World.TileSideInPixels) / (rat32)(World.TileSideInMeters);
	World.ViewLeftOffset = -(World.TileSideInPixels / 2);
	World.ViewTopOffset = 0.0f;
	World.TileMaps = (tile_map *)(TileMaps);
	
	rat32 PlayerWidth = World.TileSideInMeters * 0.75f;
	rat32 PlayerHeight = World.TileSideInMeters * 0.75f;
	
	game_state *State = (game_state *)Memory->PermanentPtr;
	if(!Memory->Initialized) {
		State->PlayerPos.TileMapX = 0;
		State->PlayerPos.TileMapY = 0;
		State->PlayerPos.TileX = 1;
		State->PlayerPos.TileY = 1;
		State->PlayerPos.OffsetX = World.TileSideInMeters * 0.125f;
		State->PlayerPos.OffsetY = World.TileSideInMeters * 0.125f;
		Memory->Initialized = true;
	}
	
	tile_map *CurrentTileMap = GetTileMap(&World, State->PlayerPos.TileMapX, State->PlayerPos.TileMapY);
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
			rat32 PlayerSpeed = 2.0f;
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
			world_position NewPlayerPos = State->PlayerPos;
			NewPlayerPos.OffsetX += PlayerDirX;
			NewPlayerPos.OffsetY += PlayerDirY;
			CanonicalizeWorldPosition(&World, &NewPlayerPos);
			
			// TODO: Make up a way to check a rectangle within tile map?
			world_position NewPlayerUpperLeft = NewPlayerPos;
			CanonicalizeWorldPosition(&World, &NewPlayerUpperLeft); // TODO: Offset object coord origin.
			world_position NewPlayerUpperRight = NewPlayerUpperLeft;
			NewPlayerUpperRight.OffsetX = NewPlayerUpperLeft.OffsetX + PlayerWidth;
			CanonicalizeWorldPosition(&World, &NewPlayerUpperRight);
			world_position NewPlayerBottomLeft = NewPlayerUpperLeft;
			NewPlayerBottomLeft.OffsetY = NewPlayerUpperLeft.OffsetY + PlayerHeight;
			CanonicalizeWorldPosition(&World, &NewPlayerBottomLeft);
			world_position NewPlayerBottomRight = NewPlayerUpperLeft;
			NewPlayerBottomRight.OffsetX = NewPlayerUpperLeft.OffsetX + PlayerWidth;
			NewPlayerBottomRight.OffsetY = NewPlayerUpperLeft.OffsetY + PlayerHeight;
			CanonicalizeWorldPosition(&World, &NewPlayerBottomRight);
			
			if(CheckWorldPoint(&World, NewPlayerUpperLeft) && CheckWorldPoint(&World, NewPlayerUpperRight) && CheckWorldPoint(&World, NewPlayerBottomLeft) && CheckWorldPoint(&World, NewPlayerBottomRight)) { // TODO: Simplify these four checks into CheckWorldRect().
				State->PlayerPos = NewPlayerPos;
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
			rat32 X = (World.TileSideInPixels * Column) + World.ViewLeftOffset;
			rat32 Y = (World.TileSideInPixels * Row) + World.ViewTopOffset;
			DrawRectangle(Buffer, X, Y, World.TileSideInPixels, World.TileSideInPixels, (TileValue == 1) ? White : MidGrey);
			if(Column == State->PlayerPos.TileX && Row == State->PlayerPos.TileY) {
				DrawRectangle(Buffer, X, Y, World.TileSideInPixels, World.TileSideInPixels, FullGreen);
			}
		}
	}
	rat32 RenderPlayerX = ((World.TileSideInPixels * State->PlayerPos.TileX) + (World.PixelsPerMeter * State->PlayerPos.OffsetX)) + World.ViewLeftOffset;
	rat32 RenderPlayerY = ((World.TileSideInPixels * State->PlayerPos.TileY) + (World.PixelsPerMeter * State->PlayerPos.OffsetY)) + World.ViewTopOffset;
	DrawRectangle(Buffer, RenderPlayerX, RenderPlayerY, World.PixelsPerMeter * PlayerWidth, World.PixelsPerMeter * PlayerHeight, FullRed);
}

#pragma endregion

#pragma region SOUND

extern "C" void GameSoundOutput(PH_thread_context *Thread, game_memory *Memory, sound_buffer *Buffer) {
	game_state *State = (game_state *)Memory->PermanentPtr;
	rat32 temp = 0;
	SineOutput(Buffer, State->Sound.ToneHertz, State->Sound.ToneVolume, &temp);
}

#pragma endregion