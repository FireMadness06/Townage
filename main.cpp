#include <stdio.h>
#include <math.h>
#include <thread>
#include <vector>
#include <algorithm>
#include <iostream>
#include <string>
#include <future>
#include <iostream>
#include <chrono>
#include <ctime>
#include "raylib.h"
#include "raymath.h"
#include "fastnoiselite.h"
#include "misc.h"

using namespace std::chrono_literals;

//-----------Global Variables-------------------------------------------------------

//Resolution of the window
const int screenwidth = 1600;
const int screenheight = 900;

//Size of the "play area" in tiles
const int playwidth = 500;
const int playheight = 500;

//How many pixels one tile is
const int tilesize = 32;

//How much time passes between ticks
const std::chrono::milliseconds ticktime = 2000ms;

//How fast the tick time ticks down, as a multiplier
float tickspeed = 1.0f;

//The storage vectors for the base landscape tiles, the nature tiles (trees and rocks) and the citizens
std::vector<Vector4> tiles;
std::vector<Vector4> nature;
std::vector<person> citizens;

//A global variable for the available cores of the computer's CPU
unsigned int cpucores;

//Whether or not the landscape needs to be re-rendered onto the texture (in case something changes)
bool refresh = true;

//An empty tile structure object for writing info about the current tile into
tile tileinfo{};

//How many people get spawned at the beginning
int startingcitizens = 100;

//An empty storage vector for storing what tiles are currently in the selected square
std::vector<Vector2> selection;

//How big the selectionarea is on default
int selectionarea = 10;

//An empty jthread object for calling the entity function via the if statement below, without making a new thread object every time
std::jthread updateentities;

//Whether or not the entities are currently being updated on the update thread
bool updatethread = false;

//-----------Functions--------------------------------------------------------

//A function for generating fractal noise, to be called on a seperate thread
FastNoiseLite generatenoise(float resolution, int octaves, int mode)
{
	if (mode == 1)
	{
		FastNoiseLite noise;
		noise.SetFractalType(FastNoiseLite::FractalType_FBm);
		noise.SetFractalOctaves(octaves);
		noise.SetSeed(GetRandomValue(-99999, 999999));
		noise.SetFrequency(resolution);
		return noise;
	}
	else if (mode == 2)
	{
		FastNoiseLite noise;
		noise.SetNoiseType(FastNoiseLite::NoiseType_Perlin);
		noise.SetSeed(GetRandomValue(-99999, 999999));
		noise.SetFrequency(resolution);
		return noise;
	}
}

//A function for generating terrain, to be called on a seperate thread
void generate(int slicewidth, int sliceheight, FastNoiseLite noiseland, FastNoiseLite noisenature, FastNoiseLite noisemineral, int index)
{
	//Defines the first and last row
	int starty = sliceheight * index;
	int endy = sliceheight * (index + 1);

	//If this is the last part of the terrain, then just make the last row the final row of the defined playheight, to avoid rounding errors
	if (index == cpucores - 1) endy = playheight;

	//If index is 0 (this is the first time this is called), then do the next stuff seperately, since it has to start from 0
	for (int x = 0; x < slicewidth; x++)
	{
		for (int y = starty; y < endy; y++)
		{
			if (noiseland.GetNoise(float(x), float(y)) > -0.3f)
			{
				tiles[y * slicewidth + x] = Vector4(x, y, 1, GetRandomValue(0, 1));
				if (noisenature.GetNoise(float(x), float(y)) > 0.4f)
				{
					nature[y * slicewidth + x] = Vector4(x, y, 1, GetRandomValue(0, 1));
				}
				else if (noisemineral.GetNoise(float(x), float(y)) > 0.7f)
				{
					int rand = GetRandomValue(0, 10);
					if (rand == 1)
					{
						nature[y * slicewidth + x] = Vector4(x, y, 3, GetRandomValue(0, 1));
					}
					else
					{
						nature[y * slicewidth + x] = Vector4(x, y, 2, GetRandomValue(0, 1));
					}
				}
			}
			if (noiseland.GetNoise(float(x), float(y)) <= -0.3f and noiseland.GetNoise(float(x), float(y)) > -0.4f)
			{
				tiles[y * slicewidth + x] = Vector4(x, y, 2, GetRandomValue(0, 1));
				if (noisenature.GetNoise(float(x), float(y)) > 0.4f)
				{
					nature[y * slicewidth + x] = Vector4(x, y, 1, GetRandomValue(0, 1));
				}
				else if (noisemineral.GetNoise(float(x), float(y)) > 0.7f)
				{
					int rand = GetRandomValue(0, 10);
					if (rand == 1)
					{
						nature[y * slicewidth + x] = Vector4(x, y, 3, GetRandomValue(0, 1));
					}
					else
					{
						nature[y * slicewidth + x] = Vector4(x, y, 2, GetRandomValue(0, 1));
					}
				}
			}
			if (noiseland.GetNoise(float(x), float(y)) <= -0.4f and noiseland.GetNoise(float(x), float(y)) > -0.5f)
			{
				tiles[y * slicewidth + x] = Vector4(x, y, 3, GetRandomValue(0, 1));
			}
			if (noiseland.GetNoise(float(x), float(y)) <= -0.5f)
			{
				tiles[y * slicewidth + x] = Vector4(x, y, 4, GetRandomValue(0, 1));
			}	
		}

	}
}

//A function for updating everything that doesn't need constant updates (like the world tiles)
void UpdateDraw(float mousex, float mousey, Texture worldtileatlastexture, Texture naturetileatlastexture, Texture humantileatlastexture, int mode)
{
	if (mode == 1)
	{
		for (int ti = 0; ti < tiles.size(); ti++)
		{
			if (tiles.at(ti).z == 1)
			{
				DrawTextureRec(worldtileatlastexture, Rectangle(0, tiles.at(ti).w * 32, 32, 32), Vector2{ tiles.at(ti).x * tilesize, tiles.at(ti).y * tilesize }, WHITE);
			}
			else
			{
				DrawTextureRec(worldtileatlastexture, Rectangle(((tiles.at(ti).z - 1) * 34), tiles.at(ti).w * 32, 32, 32), Vector2{ tiles.at(ti).x * tilesize, tiles.at(ti).y * tilesize }, WHITE);
			}

			if (nature.at(ti).z == 1)
			{
				DrawTextureRec(naturetileatlastexture, Rectangle(0, nature.at(ti).w * 32, 32, 32), Vector2{ nature.at(ti).x * tilesize, nature.at(ti).y * tilesize }, WHITE);
			}
			else
			{
				DrawTextureRec(naturetileatlastexture, Rectangle(((nature.at(ti).z - 1) * 34), nature.at(ti).w * 32, 32, 32), Vector2{ nature.at(ti).x * tilesize, nature.at(ti).y * tilesize }, WHITE);
			}
		}
		refresh = false;
	}
	else if (mode == 2)
	{
		for (int i = 0; i < citizens.size(); i++)
		{
			DrawTextureRec(humantileatlastexture, Rectangle(0, citizens.at(i).sex * 32, 32, 32), Vector2{ citizens.at(i).position.x * tilesize, citizens.at(i).position.y * tilesize }, WHITE);
		}
	}

}

//A function for returning the current tile struct and it's associating info, based on the position given
tile FindTileType(int x, int y)
{
	//If y is 0 then only the x variable is of import
	if (y == 0)
	{
		return tilelist[tiles.at(x).z - 1];
	}
	//If not, then the y variable is taken times the width of the play area, added onto the x position given
	else
	{
		return tilelist[tiles.at((y * playwidth)+x).z - 1];
	}

}

//A function for calculating a square centered on the given position and made as big as the size demands, to be written into the given vector
void TileAreaSelect(int size, int xstart, int ystart, std::vector<Vector2>& select)
{
	//The given vector is cleared, to make sure nothing is left over from any previous selections
	select.clear();

	//The vector gets resized to the needed size of elements (two times both sides to make an area), if it isn't already big enough
	if (select.size() < (size * size))
	{
		select.reserve(size * size);
	}

	//The positions get half the given size subtracted from them, to shift the square, so instead of the mouse (or the point that serves as the square origin) isn't on the upper left, but in the middle
	ystart = ystart - (size / 2);
	xstart = xstart - (size / 2);

	//Loops through every square inside the given start points and the size, before adding it onto the given vector
	for (int y = ystart; y < ystart + size; y++)
	{
		for (int x = xstart; x < xstart + size; x++)
		{
			select.emplace_back(x, y);
		}
	}
}

//A function for updating the entities of the world, to be called on a seperate thread (or perhaps multiple)
void UpdateEntities(int vectorstart, int vectorend)
{
	//The thread waits for the given ticktime before updating
	std::this_thread::sleep_for(ticktime / tickspeed);

	//Establishes a fresh, unique vector for every time the update is called, to store every possible position to move to for the given citizen
	std::vector<Vector2> possiblePos;

	//Loops through the given vector start and end, in case multiple threads share the number of pawns in batches
	for (int i = vectorstart; i < vectorend; i++)
	{
		//Establishes a check on whether or not the citizen currently being worked on has succesfully moved or not
		bool moved = false;
		
		//Clears the vector, just to make sure there is nothing left over from previous operations
		possiblePos.clear();

		//Uses the area select function to check the given citizens surrounding tiles, as far as awarness dictates
		TileAreaSelect(citizens[i].awareness, citizens[i].position.x, citizens[i].position.y, possiblePos);
		
		//Loop to make sure the pawn doesn't give up moving after one failure
		while (moved == false)
		{
			//Establishes a variable for a random number somewhere inside the size of the possible positions
			int tilechosen = GetRandomValue(0, possiblePos.size() - 1);

			//Checks if the chosen tile is walkable, and also, via find_if, checks through the citizens vector from start to finish, establishes a lamba function [&] with a temporary C variable for the current citizen being checked, and then
			//checks via the expression at the end whether or not the current position that is picked from the list of citizens matches the planned position of the current citizen. If it does match, it would return the position, if it doesn't match it returns the last
			//iterator (position in the vector) given. So the if statement checks if that iterator was returned, meaning the planned position is not occupied by a citizen before continuing
			if (FindTileType(possiblePos[tilechosen].x, possiblePos[tilechosen].y).walkable == true and std::find_if(citizens.begin(), citizens.end(), [&](const auto& c) {return c.position.x == possiblePos[tilechosen].x && c.position.y == possiblePos[tilechosen].y;}) == citizens.end())
			{
				//Changes the current citizens position to the chosen tile and flags the movement as successful
				citizens[i].position = Vector2{ possiblePos[tilechosen].x, possiblePos[tilechosen].y };
				moved = true;
			}
			else
			{
				//If the above conditions are not met, then the tile that was chosen gets deleted from the list, so it doesn't get checked endlessly
				possiblePos.erase(possiblePos.begin() + tilechosen);
			}
			//If there are not possible positions left, then the movemenet is flagged as done, so the citizen doesn't search an empty list for eternity. Next update it will check all spaces again
			if (possiblePos.empty())
			{
				moved = true;
			}
		}

	}

	//Sets the flag to false, so the program knows the entities are done updating and no thread is running for that function anymore
	updatethread = false;
}

int main()
{

	//Detects how many CPU cores are available. If due to an error it says 0, it defaults to 4 cores
	cpucores = std::thread::hardware_concurrency() - 2;
	if (cpucores == 0) cpucores = 4;

	//Resizes the tiles vector so it has enough space for all tiles
	tiles.resize(playwidth * playheight);
	nature.resize(playwidth * playheight);

	//Initializes the window
	InitWindow(screenwidth, screenheight, "God Game");

	//Set Target FPS
	SetTargetFPS(60);

	//Set up 2D camera, and offset it by half the height and width, so the "middle" of the camera is actually the middle of the screen, and not the top left corner
	Camera2D camera = { 0 };
	camera.target = Vector2{(tilesize * playwidth) / 2, (tilesize * playheight) / 2};
	camera.offset = Vector2{ GetRenderWidth() / 2.0f, GetRenderHeight() / 2.0f };
	camera.rotation = 0.0f;
	camera.zoom = 1.0f;

	//Reads the atlas images and wraps them into textures, also changes the texture filtering to point for clearer pixels
	Image worldtileatlas = LoadImage("Sprites/TileAtlasBaseTiles.png");
	Texture worldtileatlastexture = LoadTextureFromImage(worldtileatlas);

	Image humantileatlas = LoadImage("Sprites/TileAtlasHumans.png");
	Texture humantileatlastexture = LoadTextureFromImage(humantileatlas);

	Image naturetileatlas = LoadImage("Sprites/TileAtlasNature.png");
	Texture naturetileatlastexture = LoadTextureFromImage(naturetileatlas);

	SetTextureFilter(humantileatlastexture, TEXTURE_FILTER_POINT);
	SetTextureFilter(worldtileatlastexture, TEXTURE_FILTER_POINT);
	SetTextureFilter(naturetileatlastexture, TEXTURE_FILTER_POINT);

	//Sets up a render texture as big as the screen width and heigh, to write the map onto so it doesn't need to be redrawn all the time
	RenderTexture2D mapCache = LoadRenderTexture(playwidth * tilesize, playheight * tilesize);

	//Unloads the atlas images after loading them into a texture
	UnloadImage(worldtileatlas);
	UnloadImage(humantileatlas);
	UnloadImage(naturetileatlas);

	//Sets up mouse position axis
	int mousex;
	int mousey;

	//Calls new threads for all different noise generations, with the needed parameters for fine-tuning
	std::future<FastNoiseLite> noiselandthread = std::async(generatenoise, 0.001f, 15, 1);
	std::future<FastNoiseLite> noisenaturethread = std::async(generatenoise, 0.002f, 40, 1);
	std::future<FastNoiseLite> noisemineralthread = std::async(generatenoise, 0.01f, 40, 1);
	
	//Waits for the threads to finish
	noiselandthread.wait();
	noisenaturethread.wait();
	noisemineralthread.wait();
	
	//Fetches the returned noise to it's respective variables
	FastNoiseLite noiseland = noiselandthread.get();
	FastNoiseLite noisenature = noisenaturethread.get();
	FastNoiseLite noisemineral = noisemineralthread.get();

	//Defines a rectangle for the size of tiles in the atlas
	Rectangle atlaspicker(0, 0, 32, 32);

	//Creates a vector to store possible spawn positions for a given citizen
	std::vector<Vector2> spawnPos;
	//Calls the area square function to create a 9 x 9 square in the middle of the play area, in which it would be possible for a pawn to spawn
	TileAreaSelect(50, playwidth / 2, playheight / 2, spawnPos);

	//Loops through all the starting citizens given above in the global variables
	for (int i = 0; i < startingcitizens; i++)
	{
		//Rolls the gender of the current pawn, 0 for male, 1 for female
		int sex = GetRandomValue(0, 1);

			//If a pawn is male, it gets created in the citizens vector with a male first name and gender. If it is a female, then the same thing happens, but with female names and gender. Regardless of gender, every pawn has a random age and start position chosen
			//from the available ones in spawnPos.
			//The names are pulled from the lists in the misc header file!
			if (sex == 0)
			{
				citizens.emplace_back(person(human_male_firstnames[GetRandomValue(0, human_male_firstnames.size() - 1)], human_lastnames[GetRandomValue(0, human_lastnames.size() - 1)], GetRandomValue(18, 90), sex, "none", "none", Vector2{spawnPos[GetRandomValue(0,spawnPos.size() - 1)].x,spawnPos[GetRandomValue(0,spawnPos.size() - 1)].y}, {}, 3));
			}
			else
			{
				citizens.emplace_back(person(human_female_firstnames[GetRandomValue(0, human_female_firstnames.size() - 1)], human_lastnames[GetRandomValue(0, human_lastnames.size() - 1)], GetRandomValue(18, 90), sex, "none", "none", Vector2{ spawnPos[GetRandomValue(0,spawnPos.size() - 1)].x,spawnPos[GetRandomValue(0,spawnPos.size() - 1)].y}, {}, 3));
			}
	}

	//Saves the time before any generation starts
	auto start = std::chrono::high_resolution_clock::now();

	//Wraps all the threads for tile generation into brackets, so the threads get destroyed after it reaches the end bracket. Jthread (joined thread) automatically joins threads when destroyed.
	{
		//Defines a vector for the threads to go into
		std::vector<std::jthread> threads;

		//For every core in the CPU available, it loops through and starts a thread
		for (int i = 0; i < cpucores; i++)
		{
			//The started thread gets passed the width of how many tiles per row, and however many rows every core gets based on the number of cores
			threads.emplace_back(generate, playwidth, (playheight / cpucores), noiseland, noisenature, noisemineral, i);
		}
	}
	//Saves the time after all the generation is done
	auto end = std::chrono::high_resolution_clock::now();

	//Calculates how many milliseconds passed between the start time and the end time, to see how long generation takes
	std::cout << "Tile Generation took " << std::chrono::duration_cast<std::chrono::milliseconds>(end - start) << " seconds" << std::endl;

	//While ESC or the X are not pressed
	while (!WindowShouldClose())
	{
		//Updates the mouse positions
		mousex = GetScreenToWorld2D(GetMousePosition(), camera).x / tilesize;
		mousey = GetScreenToWorld2D(GetMousePosition(), camera).y / tilesize;

		//Makes sure the mouse coordinates don't go out of bounds
		if (mousey < 0)
		{
			mousey = 0;
		}
		else if (mousey > playheight)
		{
			mousey = playheight - 1;
		}

		if (mousex < 0)
		{
			mousex = 0;
		}
		else if (mousex > playwidth)
		{
			mousex = playwidth - 1;
		}

		//Checks if the mouse wheel moved
		if (GetMouseWheelMove() != 0.0f and IsMouseButtonDown(MOUSE_BUTTON_LEFT) == false and IsMouseButtonDown(MOUSE_BUTTON_RIGHT) == false)
		{
			//Stores the old mouse zoom to compare to the current one
			float oldmousezoom = camera.zoom;

			//Zooms the camera based off of the mouse wheel, by calculating the natural logarithm of the zoom. It calculates e (eulers number) to the power of the natural logarithm (base-e) of camera.zoom (current zoom) and the mousewheel times 0.1. This results in a zoom
			//that is adjusted for the current zoom level, so the closer the zoom is, the bigger the number gets, and the farther the zoom is, the smaller the number gets. Otherwise, using percentage based zoom, the further in you go, the less of an impact the miniscule
			//number of the new zoom will make, and the further out you go, the bigger impact the big new zoom will make, proportionally
			camera.zoom = expf(logf(camera.zoom) + ((float)GetMouseWheelMove() * 0.1f));

			//If the old mouse zoom is not like the current one, then update the view
			if (oldmousezoom != camera.zoom)
			{
				refresh = false;
			}

			//If the left mouse button is held down, the camera's current target becomes adjusted by the movement of the mouse and divided by the zoom level, so the movement (DPI) stays constant at every zoom level
			//Resets the zoom if it is too far or too close
			if (camera.zoom > 3.0f) camera.zoom = 3.0f;

		}

		//Checks if the left mouse button is held
		if (IsMouseButtonDown(MOUSE_BUTTON_LEFT))
		{
			//Moves the camera opposite of the movement, so it "drags"
			camera.target = Vector2Subtract(camera.target, GetMouseDelta() / camera.zoom);

			//Checks if the mouse actually moved before updating the screen, for performance
			if(GetMouseDelta() != Vector2Zero())
			{
				refresh = false;
			}
		}

		//Checks if the right mouse button is held
		if (IsMouseButtonDown(MOUSE_BUTTON_RIGHT))
		{
			//Checks if the mouse wheel is moved and whether or not the selection area is too small or big already. If not, it changes the size of the area
			if (GetMouseWheelMove() != 0.0f and selectionarea > 0 and selectionarea <= 100)
			{
				selectionarea += (int)GetMouseWheelMove();
			}

			//Calculates a square centered on the mouse based on the size of the seleciton area
			TileAreaSelect(selectionarea, mousex, mousey, selection);
		}

		//Checks if the X key was pressed and clears the current selection if yes
		if(IsKeyPressed(KEY_X))
		{
			selection.clear();
		}

		//Change speed multiplier
		if (IsKeyPressed(KEY_ONE))
		{
			tickspeed = 1.0f;
		}

		if (IsKeyPressed(KEY_TWO))
		{
			tickspeed = 2.0f;
		}

		if (IsKeyPressed(KEY_THREE))
		{
			tickspeed = 10.0f;
		}

		if (IsKeyPressed(KEY_FOUR))
		{
			tickspeed = 100.0f;
		}

		//Rounds the position so there is no render errors on half positions
		camera.target.x = roundf(camera.target.x);
		camera.target.y = roundf(camera.target.y);
		
		//Checks if the entity update thread is currently running or not. If not, it starts a new one and flags the update as currently in progress
		if (updatethread == false)
		{
			updatethread = true;
			updateentities = std::jthread(UpdateEntities, 0, citizens.size());
		}

		//Checks if refresh is flagged true
		if (refresh == true)
		{
			//Begins the texture mode for the mapcache texture, before clearing the background, calling the update draw in mode 1, which means "update and draw terrain onto the texture", and ending the texture mode, before setting the refresh flag to false
			BeginTextureMode(mapCache);
			ClearBackground(BLACK);
			UpdateDraw(mousex, mousey, worldtileatlastexture, naturetileatlastexture, humantileatlastexture, 1);
			EndTextureMode();
		}

		//Finds the info for the currently hovered tile
		tileinfo = FindTileType(mousex, mousey);

		//Begins drawing mode, clears the background, writes all the debug text, draws the mapcache texture onto the screen, begins mode 2d, draws the red rectangle to the position of the mouse, and ends all modes
		BeginDrawing();

		//Clears the screen to black
		ClearBackground(BLACK);

		BeginMode2D(camera);
		//Draws the map texture in the middle of the screen
		DrawTextureRec(mapCache.texture, Rectangle{ 0,0,(float)mapCache.texture.width, (float)-mapCache.texture.height }, Vector2{ 0, 0 }, WHITE);

		//Draws the rectangle to show which tile the mouse is currently targeting
		DrawRectangle(mousex * tilesize, mousey * tilesize, tilesize, tilesize, RED);

		//If a selection exists, draws square lines for the selected tiles
		if (selection.size() != 0)
		{

			for (int i = 0; i < selection.size(); i++)
			{
				DrawRectangleLines(selection[i].x * tilesize, selection[i].y * tilesize, tilesize, tilesize, SKYBLUE);
			}
		}

		//Updates Draw in mode 2, which means "Draw Entities"
		UpdateDraw(mousex, mousey, worldtileatlastexture, naturetileatlastexture, humantileatlastexture, 2);
		EndMode2D();

		//Draws a lotta stats onto the screen for debugging
		DrawText(std::to_string(mousex).c_str(), 0, 0, 50, RED);
		DrawText(std::to_string(mousey).c_str(), 100, 0, 50, BLUE);
		DrawText(std::to_string(GetFPS()).c_str(), 200, 0, 50, WHITE);
		DrawText(std::to_string(citizens.size()).c_str(), 300, 0, 50, PINK);
		DrawText(tileinfo.name.c_str(), 0, 100, 50, RED);

		//Draws all the names of all the citizens onto the screen
		for(int i = 0; i < citizens.size(); i++)
		{
			DrawText(citizens[i].first_name.c_str(), 400, 50 * i, 20, WHITE);
			DrawText(citizens[i].last_name.c_str(), 500, 50 * i, 20, WHITE);
		}

		EndDrawing();

	}

	CloseWindow();
}