#pragma once

#include <algorithm>
#include <array>
#include <random>
#include <vector>

struct MazeCell
{
    int X;
    int Y;

    bool operator==(MazeCell Other) const { return X == Other.X && Y == Other.Y; }
    MazeCell operator+(MazeCell Other) const { return {X + Other.X, Y + Other.Y}; }
};

struct GridMaze
{
    inline static constexpr std::array<MazeCell, 4> Directions{{{1, 0}, {-1, 0}, {0, 1}, {0, -1}}};
    int Width = 0;
    int Height = 0;
    int InitialBeacons = 0;
    MazeCell Player{1, 1};
    MazeCell Exit{1, 1};
    std::vector<unsigned char> Open;
    std::vector<MazeCell> Beacons;

    int Index(MazeCell Cell) const { return Cell.Y * Width + Cell.X; }
    bool Inside(MazeCell C) const { return C.X > 0 && C.Y > 0 && C.X < Width - 1 && C.Y < Height - 1; }
    bool Walkable(MazeCell Cell) const { return Inside(Cell) && Open[Index(Cell)] != 0; }

    void Generate(int Sector)
    {
        Width = 11 + Sector * 4;
        Height = 9 + Sector * 2;
        Open.assign(Width * Height, 0);
        Beacons.clear();
        Player = {1, 1};
        std::mt19937 Rng(319 + Sector * 137);
        std::vector<MazeCell> Stack{Player};
        Open[Index(Player)] = 1;
        while (!Stack.empty())
        {
            const MazeCell Here = Stack.back();
            auto Shuffled = Directions;
            std::shuffle(Shuffled.begin(), Shuffled.end(), Rng);
            bool Expanded = false;
            for (const MazeCell Direction : Shuffled)
            {
                const MazeCell Between = Here + Direction;
                const MazeCell Next = Between + Direction;
                if (!Inside(Next) || Walkable(Next))
                    continue;
                Open[Index(Between)] = Open[Index(Next)] = 1;
                Stack.push_back(Next);
                Expanded = true;
                break;
            }
            if (!Expanded)
                Stack.pop_back();
        }

        // Add cross-links, giving players optional routes between branches.
        for (int Y = 1; Y < Height - 1; ++Y)
        {
            for (int X = 1; X < Width - 1; ++X)
            {
                if ((X + Y) % 2 == 1 && Rng() % 9 == 0)
                    Open[Index({X, Y})] = 1;
            }
        }

        const auto Routes = Distances(Player);
        std::vector<MazeCell> Rooms;
        for (int Y = 1; Y < Height - 1; Y += 2)
            for (int X = 1; X < Width - 1; X += 2)
                if (!(MazeCell{X, Y} == Player))
                    Rooms.push_back({X, Y});

        std::stable_sort(Rooms.begin(), Rooms.end(), [&](MazeCell A, MazeCell B)
        {
            return Routes[Index(A)] < Routes[Index(B)];
        });
        Exit = Rooms.back();
        Rooms.pop_back();
        InitialBeacons = Sector + 2;
        for (int I = 1; I <= InitialBeacons; ++I)
            Beacons.push_back(Rooms[(I * Rooms.size()) / (InitialBeacons + 1)]);
        const auto ExitRoutes = Distances(Exit);
        const auto IsSideRoom = [&](MazeCell Room)
        {
            return Routes[Index(Room)] + ExitRoutes[Index(Room)] > Routes[Index(Exit)];
        };
        if (std::none_of(Beacons.begin(), Beacons.end(), IsSideRoom))
        {
            const auto SideRoom = std::find_if(Rooms.begin(), Rooms.end(), IsSideRoom);
            if (SideRoom != Rooms.end())
                Beacons.front() = *SideRoom;
        }
    }

    std::vector<int> Distances(MazeCell Origin) const
    {
        std::vector<int> Distance(Width * Height, -1);
        std::vector<MazeCell> Queue{Origin};
        Distance[Index(Origin)] = 0;
        for (std::size_t I = 0; I < Queue.size(); ++I)
        {
            const MazeCell Here = Queue[I];
            for (const MazeCell Direction : Directions)
            {
                const MazeCell Next = Here + Direction;
                if (Walkable(Next) && Distance[Index(Next)] < 0)
                {
                    Distance[Index(Next)] = Distance[Index(Here)] + 1;
                    Queue.push_back(Next);
                }
            }
        }
        return Distance;
    }

    bool Step(MazeCell Direction)
    {
        const MazeCell Next = Player + Direction;
        if (!Walkable(Next))
            return false;
        Player = Next;
        const auto Found = std::find(Beacons.begin(), Beacons.end(), Player);
        if (Found != Beacons.end())
            Beacons.erase(Found);
        return true;
    }

    bool Complete() const { return Beacons.empty() && Player == Exit; }
};
