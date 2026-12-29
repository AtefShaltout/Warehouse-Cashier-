// users.cpp
#include "users.h"
#include "input.h"
#include <iomanip>
#include <iostream>

// Linear search: returns the position of the active user, or -1.
int findUser(const vector<User>& list, const string& name)
{
    int position = -1;
    for (int i = 0; i < (int)list.size() && position == -1; i++)
    {
        if (isValid(list[i]) && list[i].active && list[i].name == name)
        {
            position = i;
        }
    }
    return position;
}

bool hasAdmin(const RecordFile<User>& usersFile)
{
    vector<User> list = usersFile.readAll();
    bool found = false;
    for (int i = 0; i < (int)list.size() && !found; i++)
    {
        if (isValid(list[i]) && list[i].active && list[i].role == Role::Admin)
        {
            found = true;
        }
    }
    return found;
}

// Asks for a new name and password. The name must not be used by an active user.
static User readNewUser(const vector<User>& list, Role role)
{
    string name = readText("User name: ", NAME_SIZE);
    while (findUser(list, name) != -1)
    {
        cout << "This name is already used.\n";
        name = readText("User name: ", NAME_SIZE);
    }
    string password = readText("Password: ", PASSWORD_SIZE);

    User user;
    copyText(user.name, NAME_SIZE, name);
    copyText(user.password, PASSWORD_SIZE, password);
    user.role = role;
    return user;
}

bool createFirstAdmin(RecordFile<User>& usersFile)
{
    cout << "\nThere is no Admin yet. Create the Admin account.\n";
    User admin = readNewUser(usersFile.readAll(), Role::Admin);
    bool saved = usersFile.append(admin);
    if (saved)
    {
        cout << "Admin account created.\n";
    }
    else
    {
        cout << "Error: could not write the users file.\n";
    }
    return saved;
}

bool login(const RecordFile<User>& usersFile, User& currentUser)
{
    string name = readText("User name: ", NAME_SIZE);
    string password = readText("Password: ", PASSWORD_SIZE);

    vector<User> list = usersFile.readAll();
    int position = findUser(list, name);
    if (position == -1 || list[position].password != password)
    {
        cout << "Wrong user name or password.\n";
        return false;
    }
    currentUser = list[position];
    return true;
}

// Asks for the password of the same account again.
bool confirmPassword(const User& currentUser, int attempts)
{
    bool correct = false;
    while (attempts > 0 && !correct)
    {
        string password = readText("Enter your password again: ", PASSWORD_SIZE);
        attempts--;
        if (currentUser.password == password)
        {
            correct = true;
        }
        else
        {
            cout << "Wrong password. Attempts left: " << attempts << "\n";
        }
    }
    return correct;
}

// Admin manages Managers and Sellers. Manager manages Sellers only.
// Nobody manages an Admin, so the Admin account can not be deleted.
bool canManage(Role current, Role target)
{
    if (current == Role::Admin)
    {
        return target != Role::Admin;
    }
    return current == Role::Manager && target == Role::Seller;
}

static void showUsers(const RecordFile<User>& usersFile)
{
    vector<User> list = usersFile.readAll();
    cout << "\n" << left << setw(NAME_SIZE) << "Name" << "Role\n";
    for (int i = 0; i < (int)list.size(); i++)
    {
        if (isValid(list[i]) && list[i].active)
        {
            cout << left << setw(NAME_SIZE) << list[i].name << roleName(list[i].role) << "\n";
        }
    }
}

static void addUser(RecordFile<User>& usersFile, const User& currentUser)
{
    Role role = Role::Seller;
    if (canManage(currentUser.role, Role::Manager))
    {
        int choice = readInt("Role (1 = Manager, 2 = Seller): ", 1, 2);
        if (choice == 1)
        {
            role = Role::Manager;
        }
    }

    User user = readNewUser(usersFile.readAll(), role);
    if (usersFile.append(user))
    {
        cout << roleName(role) << " added.\n";
    }
    else
    {
        cout << "Error: could not write the users file.\n";
    }
}

static void deleteUser(RecordFile<User>& usersFile, const User& currentUser)
{
    string name = readText("Name of the user to delete: ", NAME_SIZE);
    vector<User> list = usersFile.readAll();
    int position = findUser(list, name);

    if (position == -1)
    {
        cout << "User not found.\n";
    }
    else if (!canManage(currentUser.role, list[position].role))
    {
        cout << "You are not allowed to delete this user.\n";
    }
    else if (readYesNo("Delete " + name + "?"))
    {
        User user = list[position];
        user.active = false;
        if (usersFile.writeAt(position, user))
        {
            cout << "User deleted.\n";
        }
        else
        {
            cout << "Error: could not write the users file.\n";
        }
    }
}

void usersMenu(RecordFile<User>& usersFile, const User& currentUser)
{
    int choice = 0;
    do
    {
        cout << "\n--- Users ---\n"
             << "1. Show users\n"
             << "2. Add user\n"
             << "3. Delete user\n"
             << "0. Back\n";
        choice = readInt("Choice: ", 0, 3);
        switch (choice)
        {
        case 1:
            showUsers(usersFile);
            break;
        case 2:
            addUser(usersFile, currentUser);
            break;
        case 3:
            deleteUser(usersFile, currentUser);
            break;
        }
    } while (choice != 0);
}
