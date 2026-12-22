#include "raylib.h"
#include <vector>
#include <string>
#include <fstream>
#include <map>
#include <stdexcept>
using namespace std;

//==================Database class : to store and manuplate the users' data and stats========================
class Database
//-----------------------three public attributes--------------------------------------
{
public:
    // 1) Map -> stores pair of usernaem and password
    map<string, string> users;

    // 2) Structure -> stores each user's match records (matchoutn, wincount, loscount, besttime)
    struct Stats
    {
        int played = 0, won = 0, lost = 0;
        float bestEasy = 9999.0f, bestMedium = 9999.0f, bestHard = 9999.0f;
        // to make the compare time < bestEasy,bestMedium, bestHard work properly
    };

    // 3) Map_2 -> combine a specific user wiht its stats
    map<string, Stats> records;

    //---------------------One constructor -----------------------------------------------------
    Database()
    {
        ifstream f1("security.txt");
        string u, p;
        while (f1 >> u >> p)
            users[u] = p;
        f1.close();
        ifstream f2("record.txt");
        Stats s;
        while (f2 >> u >> s.played >> s.won >> s.lost >> s.bestEasy >> s.bestMedium >> s.bestHard)
            records[u] = s;
        f2.close();
    }

    //------------------------------three methods----------------------------------------------
    // 1) saveall -> update user info (password and username) and match stats
    // [similar to the data base consructor this just do the writting part]
    void saveAll()
    {
        ofstream f1("security.txt");
        for (auto const &pair : users)
            f1 << pair.first << " " << pair.second << "\n";
        f1.close();
        ofstream f2("record.txt");
        for (auto const &pair : records)
            f2 << pair.first << " " << pair.second.played << " " << pair.second.won << " " << pair.second.lost << " " << pair.second.bestEasy << " " << pair.second.bestMedium << " " << pair.second.bestHard << "\n";
        f2.close();
    }

    // 2) attemptAuth -> authenticate the user by checking the username and
    // password stored in the security.txt file
    string attemptAuth(string u, string p, bool isSignup)
    {
        if (u.empty() || p.empty())
            throw invalid_argument("Fields cannot be empty!");
        for (size_t i = 0; i < u.length(); i++)
            if (u[i] == ' ')
                throw invalid_argument("No spaces allowed in Foodie's Name!");
        for (size_t i = 0; i < p.length(); i++)
            if (p[i] == ' ')
                throw invalid_argument("No spaces allowed in Token Number!");

        if (isSignup)
        {
            if (users.count(u))
                throw runtime_error("Foodie already exists!");
            if (p.length() < 8)
                throw length_error("Token Number: Min 8 chars!");
            // when the username is unique and pass >= 8 then add assign them to the map
            users[u] = p;
            // and also assign a stats to that user's profile
            records[u] = Stats();
            // now, callign the saveAll function will fetch all that assigned value
            // and store them to security and records txt files
            saveAll();
            return "Registration Success! Enter Hotel now.";
        }

        // else => tryign to log in (clicked log in button)
        // now, check if the password and user name matched
        if (!users.count(u) || users[u] != p)
            throw runtime_error("Invalid Foodie's Name or Token Number!");
        return "DONE";
    }

    // 3) updaterecord -> update the stats of that user
    void updateRecord(string u, int level, bool isWin, float time)
    {
        // update match count
        records[u].played++;
        // update the best time according to the level only if the user won the game
        if (isWin)
        {
            records[u].won++;
            if (level == 1 && time < records[u].bestEasy)
                records[u].bestEasy = time;
            else if (level == 2 && time < records[u].bestMedium)
                records[u].bestMedium = time;
            else if (level == 3 && time < records[u].bestHard)
                records[u].bestHard = time;
        }
        // not won -> lost so, update lost count
        else
            records[u].lost++;
        saveAll();
    }
};
