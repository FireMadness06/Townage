#include <stdio.h>
#include <math.h>
#include <thread>
#include <vector>
#include <algorithm>
#include <iostream>
#include <string>
#include <future>
#include <iostream>
#include <ctime>
#include "raylib.h"
#include "raymath.h"
#include "fastnoiselite.h"
#include "structsandclasses.h"


const int screenwidth = 1600;
const int screenheight = 900;

const int playwidth = 500;
const int playheight = 100;

const int tilesize = 32;

std::vector<Vector4> tiles;

unsigned int cpucores;

bool refresh = true;

//A function for updating everything that doesn't need constant updates (like the world tiles)
void UpdateDraw(Camera2D camera, float mousex, float mousey, Texture worldtileatlastexture)
{
	BeginMode2D(camera);

	for (int tile = 0; tile < tiles.size(); tile++)
	{
		if (tiles.at(tile).z == 1)
		{
			DrawTextureRec(worldtileatlastexture, Rectangle(0, tiles.at(tile).w * 32, 32, 32), Vector2(tiles.at(tile).x * tilesize, tiles.at(tile).y * tilesize), WHITE);
		}
		else
		{
			DrawTextureRec(worldtileatlastexture, Rectangle(((tiles.at(tile).z - 1) * 34), tiles.at(tile).w * 32, 32, 32), Vector2(tiles.at(tile).x * tilesize, tiles.at(tile).y * tilesize), WHITE);
		}
	}

	EndMode2D();
}

//A function for generating fractal noise, to be called on a seperate thread
FastNoiseLite generatenoise(float resolution)
{
	FastNoiseLite noise;
	noise.SetFractalType(FastNoiseLite::FractalType_FBm);
	noise.SetFractalOctaves(4);
	noise.SetSeed(GetRandomValue(-99999, 999999));
	noise.SetFrequency(resolution);
	return noise;
}

//A function for generating terrain, to be called on a seperate thread
void generateterrain(int slicewidth, int sliceheight, FastNoiseLite noiseland, int index)
{
	//Defines the first and last row
	int starty = sliceheight * index;
	int endy = sliceheight * (index + 1);

	//If this is the last part of the terrain, then just make the last row the final row of the defined playheight, to avoid rounding errors
	if (index == cpucores - 1) endy = playheight;

	//If index is 0 (this is the first time this is called), then do the next stuff seperately, since it has to start from 0
	if (index == 0)
	{
		for (int x = 0; x < slicewidth; x++)
		{
			for (int y = 0; y < sliceheight; y++)
			{
				if (noiseland.GetNoise(float(x), float(y)) > -0.2f)
				{
					tiles[y * slicewidth + x] = Vector4(x, y, 1, GetRandomValue(0,1));
				}
				if (noiseland.GetNoise(float(x), float(y)) <= -0.2f and noiseland.GetNoise(float(x), float(y)) > -0.3f)
				{
					tiles[y * slicewidth + x] = Vector4(x, y, 2, GetRandomValue(0, 1));
				}
				if (noiseland.GetNoise(float(x), float(y)) <= -0.3f and noiseland.GetNoise(float(x), float(y)) > -0.4f)
				{
					tiles[y * slicewidth + x] = Vector4(x, y, 3, GetRandomValue(0, 1));
				}
				if (noiseland.GetNoise(float(x), float(y)) <= -0.4f)
				{
					tiles[y * slicewidth + x] = Vector4(x, y, 4, GetRandomValue(0, 1));
				}

			}
		}
	}
	//If it isn't the first index, then do it regularly for all the other rows
	else
	{
		for (int x = 0; x < slicewidth; x++)
		{
			for (int y = starty; y < endy; y++)
			{
				if (noiseland.GetNoise(float(x), float(y)) > -0.2f)
				{
					tiles[y * slicewidth + x] = Vector4(x, y, 1, GetRandomValue(0, 1));
				}
				if (noiseland.GetNoise(float(x), float(y)) <= -0.2f and noiseland.GetNoise(float(x), float(y)) > -0.3f)
				{
					tiles[y * slicewidth + x] = Vector4(x, y, 2, GetRandomValue(0, 1));
				}
				if (noiseland.GetNoise(float(x), float(y)) <= -0.3f and noiseland.GetNoise(float(x), float(y)) > -0.4f)
				{
					tiles[y * slicewidth + x] = Vector4(x, y, 3, GetRandomValue(0, 1));
				}
				if (noiseland.GetNoise(float(x), float(y)) <= -0.4f)
				{
					tiles[y * slicewidth + x] = Vector4(x, y, 4, GetRandomValue(0, 1));
				}

			}
		}

	}
}

int main()
{
	//Detects how many CPU cores are available. If due to an error it says 0, it defaults to 4 corse
	cpucores = std::thread::hardware_concurrency();
	if (cpucores == 0) cpucores = 4;

	//Resizes the tiles vector so it has enough space for all tiles
	tiles.resize(playwidth * playheight);

	//Initializes the window
	InitWindow(screenwidth, screenheight, "God Game");

	//Set Target FPS
	SetTargetFPS(120);

	//Set up 2D camera, and offset it by half the height and width, so the "middle" of the camera is actually the middle of the screen, and not the top left corner
	Camera2D camera = { 0 };
	camera.target = Vector2{(tilesize * playwidth) / 2, (tilesize * playheight) / 2};
	camera.offset = Vector2{ GetRenderWidth() / 2.0f, GetRenderHeight() / 2.0f };
	camera.rotation = 0.0f;
	camera.zoom = 1.0f;

	//Reads the atlas images and wraps them into textures, also changes the texture filtering to point for clearer pixels
	Image worldtileatlas = LoadImage("Sprites/TileAtlasBaseTiles.png");
	Texture worldtileatlastexture = LoadTextureFromImage(worldtileatlas);
	SetTextureFilter(worldtileatlastexture, TEXTURE_FILTER_POINT);

	//Sets up a render texture as big as the screen width and heigh, to write the map onto so it doesn't need to be redrawn all the time
	RenderTexture2D mapCache = LoadRenderTexture(screenwidth, screenheight);

	//Unloads the atlas images after loading them into a texture
	UnloadImage(worldtileatlas);

	//Sets up mouse position axis
	int mousex;
	int mousey;

	//Calls a new thread for the noise generation
	std::future<FastNoiseLite> noiselandthread = std::async(generatenoise, 0.01f);

	//Waits for the thread to finish
	noiselandthread.wait();
	
	//Fetches the returned noise to noiseland
	FastNoiseLite noiseland = noiselandthread.get();

	//Defines a rectangle for the size of tiles in the atlas
	Rectangle atlaspicker(0, 0, 32, 32);

	//Wraps all the threads for tile generation into brackets, so the threads get destroyed after it reaches the end bracket. Jthread (joined thread) automatically joins threads when destroyed.
	{
		//Defines a vector for the threads to go into
		std::vector<std::jthread> threads;

		//For every core in the CPU available, it loops through and starts a thread
		for (int i = 0; i < cpucores; i++)
		{
			//The started thread gets passed the width of how many tiles per row, and however many rows every core gets based on the number of cores
			threads.emplace_back(generateterrain, playwidth, (playheight / cpucores), noiseland, i);
		}
	}

	//While ESC or the X are not pressed
	while (!WindowShouldClose())
	{
		//Updates the mouse positions
		mousex = GetScreenToWorld2D(GetMousePosition(), camera).x / tilesize;
		mousey = GetScreenToWorld2D(GetMousePosition(), camera).y / tilesize;

		//Checks if the mouse wheel moved
		if (GetMouseWheelMove() != 0.0f)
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
				refresh = true;
			}

			//If the left mouse button is held down, the camera's current target becomes adjusted by the movement of the mouse and divided by the zoom level, so the movement (DPI) stays constant at every zoom level
			//Resets the zoom if it is too far or too close
			if (camera.zoom > 3.0f) camera.zoom = 3.0f;
			else if (camera.zoom < 0.1f) camera.zoom = 0.1f;
		}

		//Checks if the left mouse button is held
		if (IsMouseButtonDown(MOUSE_BUTTON_LEFT))
		{
			//Moves the camera opposite of the movement, so it "drags"
			camera.target = Vector2Subtract(camera.target, GetMouseDelta() / camera.zoom);
			//Checks if the mouse actually moved before updating the screen, for performance
			if(GetMouseDelta() != Vector2Zero())
			{
				refresh = true;
			}
		}

		//Rounds the position so there is no render errors on half positions
		camera.target.x = roundf(camera.target.x);
		camera.target.y = roundf(camera.target.y);

		//Checks if refresh is flagged true
		if (refresh == true)
		{
			//Begins the texture mode for the mapcache  texture, before clearing the background, calling the update draw, which draws it all onto the textre, and ending the texture mode, before setting the refresh flag to false
			BeginTextureMode(mapCache);
			ClearBackground(BLACK);
			UpdateDraw(camera, mousex, mousey, worldtileatlastexture);
			EndTextureMode();
			refresh = false;
		}
		//Begins drawing mode, clears the background, writes all the debug text, draws the mapcache texture onto the screen, begins mode 2d, draws the red rectangle to the position of the mouse, and ends all modes
		BeginDrawing();

		ClearBackground(BLACK);
		DrawTextureRec(mapCache.texture, Rectangle{ 0,0,(float)mapCache.texture.width, (float)-mapCache.texture.height }, Vector2(0, 0), WHITE);

		DrawText(std::to_string(mousex).c_str(), 0, 0, 50, RED);
		DrawText(std::to_string(mousey).c_str(), 100, 0, 50, BLUE);
		DrawText(std::to_string(GetFPS()).c_str(), 200, 0, 50, WHITE);
		DrawText(std::to_string(noiseland.GetNoise((float)mousex, (float)mousey)).c_str(), 300, 0, 50, PINK);

		BeginMode2D(camera);
		DrawRectangle(mousex * tilesize, mousey * tilesize, tilesize, tilesize, RED);
		EndMode2D();

		EndDrawing();

	}

	CloseWindow();
}