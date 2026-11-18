#pragma once
#ifndef MISC_H
#define MISC_H

#include <string>
#include <vector>
#include <variant>
#include <string>
#include "raylib.h"

std::vector<std::string> human_male_firstnames =
{
	"Adam", "Alan", "Anthony", "Arthur",
	"Alquin", "Amir", "Alrak", "Alerbast"
};

std::vector<std::string> human_female_firstnames =
{
	"Ada", "Avory", "Ally", "Ashleigh",
	"Arir", "Apurta", "Alrakia", "Alerby"
};

std::vector<std::string> human_lastnames =
{
	"Ashenborough", "Allorty", "Appor", "Allonzi",
	"van Ashen", "Attanma", "Arrior", "Alerbastia"
};



struct tile
{
	std::string name;
	std::string type;
	bool flammable;
	int id;
	bool walkable;
	float movementspeed;

};

struct grass : tile
{
	grass() : tile{ "grass","soft",true,1,true,1.0f } {}
};

struct dirt : tile
{
	dirt() : tile{ "dirt","soft",0,2,true,1.0f } {}
};

struct sand : tile
{
	sand() : tile{ "sand","soft",0,3,true,0.9f } {}
};

struct water : tile
{
	water() : tile{ "water","liquid",0,4,false,0.3f } {}
};

class person {
	public:
		std::string first_name;
		std::string last_name;
		int age;
		int sex;
		std::string occupation;
		std::string currentaction;
		Vector2 position;
		std::vector<std::string> conditions;
		int awareness;
};

std::vector<tile> tilelist = { grass{},dirt{},sand{},water{} };

#endif MISC_H