#include "StructureCreator.h"
#include <iostream>
#include <unordered_map>

std::unordered_map<std::string, Building> buildings;
std::unordered_map<std::string, Room> rooms;

Room CreateRoom(const Coordinates& coordinates, int height, int width, const std::string& name)
{
    Room room;

    room.coordinates = coordinates;
    room.height = height;
    room.width = width;
    room.roomName = name;

    rooms[name] = room;
    return room;
}

Floor CreateFloor(const std::vector<Room> rooms)
{
    Floor floor;

    floor.rooms = rooms;
    std::cout << "Created floor" << std::endl;

    return floor;
}

Building CreateBuilding(const std::vector<Floor> floors, std::string name)
{
    Building building;
    
    building.floors = floors;
    building.name = name;
    std::cout << "Created building" << std::endl;

    buildings[name] = building;
    return building;
}