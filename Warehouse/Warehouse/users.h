// users.h : login, passwords and managing users.
#ifndef USERS_H
#define USERS_H

#include <string>
#include <vector>
#include "RecordFile.h"
#include "types.h"
using namespace std;

int findUser(const vector<User>& list, const string& name);
bool hasAdmin(const RecordFile<User>& usersFile);
bool createFirstAdmin(RecordFile<User>& usersFile);

bool login(const RecordFile<User>& usersFile, User& currentUser);
bool confirmPassword(const User& currentUser, int attempts = 3);

bool canManage(Role current, Role target);
void usersMenu(RecordFile<User>& usersFile, const User& currentUser);

#endif
