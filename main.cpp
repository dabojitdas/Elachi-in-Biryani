#include "raylib.h"
#include <vector>
#include <string>
#include <fstream>
#include <map>
#include <stdexcept>
using namespace std;

//==================Database class : to store and manuplate the users' data and stats========================
class DataBase
{
    //-----------------------three public attributes--------------------------------------
public:
    // 1) Map -> stores pair of usernaem and password
    map<string, string> users;

    // 2) Structure -> stores each user's match records (matchoutn, wincount, loscount, besttime)
    struct Stats
    {
        int won = 0;
        int lost = 0;
        int played = 0;
        float bestEasy = 9999.0f;
        float bestMedium = 9999.0f;
        float bestHard = 9999.0f; // using 9999.0f
        // to make the compare time < bestEasy,bestMedium, bestHard work properly
    };

    // 3) Map_2 -> combine a specific user wiht its stats
    map<string, Stats> user_records;

    //---------------------One constructor -----------------------------------------------------
    DataBase()
    {
        // a) Read username and passowrd from the data base
        //(here, security.txt and records.txt working as
        // the data base)
        fstream file_1;
        file_1.open("security.txt", ios::in); // i) Opening the file
        if (file_1.is_open())
        {
            string user;
            string pass;
            while (file_1 >> user >> pass)
            {
                users[user] = pass; // ii) readin that user's password
            }
            file_1.close(); // iii) closign the file after reading it
        }

        // b) Read user's recods
        fstream file_2;
        file_2.open("records.txt", ios::in); // i) opening
        if (file_2.is_open())
        {
            string user;
            Stats st;
            while (file_2 >> user >>
                   st.played >>
                   st.won >>
                   st.lost >>
                   st.bestEasy >>
                   st.bestMedium >>
                   st.bestHard)
                user_records[user] = st; // ii) reading that players's stats
        }
        file_2.close(); // iii) closing
    }

    //------------------------------three methods----------------------------------------------
    // 1) saveall -> update user info (password and username) and match stats
    // [similar to the data base consructor this just do the writting part]

    void saveAll()
    {
        // storing user info to the security.txt file
        fstream file_1;
        file_1.open("security.txt", ios::out); // i) openign
        if (file_1.is_open())
        {
            for (auto const &pair : users)
            {
                file_1 << pair.first << " " << pair.second << '\n'; // ii) writting
                // pair.first = username
                // pair.second = passwprd
                // adding an extra space so that username and password can be read
                // differently
            }
            file_1.close();
        }

        // storing user stats to the records.txt file
        fstream file_2;
        file_2.open("records.txt", ios::out);
        if (file_2.is_open())
        {
            for (auto const &pair : user_records)
            {
                file_2 << pair.first << " "
                       << pair.second.played << " "
                       << pair.second.won << " "
                       << pair.second.lost << " "
                       << pair.second.bestEasy << " "
                       << pair.second.bestMedium << " "
                       << pair.second.bestHard << '\n';
            }
            file_2.close();
        }
    }

    // 2) attemptAuth -> authenticate the user by checking the username and
    // password stored in the security.txt file

    string attemptAuthentication(string user, string pass, bool clicked_SignUp)
    {
        // ensure pass or string isn't empty
        if (user.empty() || pass.empty())
            return "This field can't be empty!";

        // ensure no space in th user
        for (int i = 0; i < user.length(); i++)
        {
            if (user[i] == ' ')
                return "Username contains no space!";
        }

        // also ensure no space in th password
        for (int i = 0; i < pass.length(); i++)
        {
            if (pass[i] == ' ')
                return "Password contains no space!";
        }

        // Clicked the sign up button
        if (clicked_SignUp)
        {
            // ensure the username is unique
            if (users.count(user))
                return "username exist! Try with different name";

            // ensure pass isn't ess than 8 characters
            if (pass.length() < 8)
                return "Token must be of minimum 8 characters!";

            // when the username is unique and pass >= 8 then add assign them to the map
            users[user] = pass;
            // and also assign a stats to that user's profile
            user_records[user] = Stats();
            // now, callign the saveAll function will fetch all that assigned value
            // and store them to security and records txt files
            saveAll();
            return "Registration Completed! Enter the hotel";
        }

        // else => tryign to log in (clicked log in button)
        // now, check if the password and user name matched
        if (!users.count(user) || users[user] != pass)
            return "Invalid username or password!";
        // else => username adn password matched
        return "All okay!!";
    }

    // 3) updaterecord -> update the stats of that user
    void updateRecord(string user, int level, bool isWin, float time)
    {
        // update match count
        user_records[user].played++;
        // update the best time according to the level only if the user won the game
        if (isWin)
        {
            user_records[user].won++;
            if (level == 1 && (user_records[user].bestEasy == 0.0 || time < user_records[user].bestEasy))
                user_records[user].bestEasy = time;
            else if (level == 2 && (user_records[user].bestMedium == 0.0 || time < user_records[user].bestMedium))
                user_records[user].bestMedium = time;
            else if (level == 3 && (user_records[user].bestHard == 0.0 || time < user_records[user].bestHard))
                user_records[user].bestHard = time;
        }
        // not won -> lost so, update lost count
        else
            user_records[user].lost++;
        saveAll();
    }
};

int main()
{
    
    return 0;
}