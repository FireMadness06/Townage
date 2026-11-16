#ifndef STRUCTSANDCLASSES_H
#define STRUCTSANDCLASSES_H

#include <string>
#include <vector>

struct {
	std::string name = "grass";
	std::string type = "soft";
	bool flammable = 1;
	int id = 1;
} grass;

struct {
	std::string name = "dirt";
	std::string type = "soft";
	bool flammable = 0;
	int id = 2;
} dirt;

struct {
	std::string name = "sand";
	std::string type = "soft";
	bool flammable = 0;
	int id = 3;
} sand;

struct {
	std::string name = "water";
	std::string type = "liquid";
	bool flammable = 0;
	int id = 4;
} water;

class person {
	public:
		std::string name;
		int age;
		int sex;
		Vector2 position;
		std::vector<std::string> conditions;
};

#endif STRUCTSANDCLASSES_H