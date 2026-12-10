// server.cpp
// QuizMaster WEB BACKEND (C++).
// A tiny web server: the browser (HTML page) sends requests, this program
// answers with JSON. It reuses our old modules (questions, files, rewards, engine).
//
// Windows: needs the linker option  -lws2_32

#include "quizmaster.h"
#include <cstdlib>
#ifdef _WIN32
  #include <winsock2.h>
  typedef SOCKET sock_t;
  #define CLOSE_SOCKET closesocket
#else
  #include <sys/socket.h>
  #include <netinet/in.h>
  #include <unistd.h>
#include <signal.h>
  typedef int sock_t;
  #define CLOSE_SOCKET close
#endif

int PORT = 8080;                   // on a hosting site this is replaced by the PORT variable
string ADMIN_PASS = getenv("ADMIN_PASS") ? getenv("ADMIN_PASS") : "26bscs";
const int TIME_LIMIT_S = 15;       // seconds per question
const int EXTRA_S = 10;            // extra time lifeline
const int MAX_SESSIONS = 50;

// ---------- Data kept in memory while the server runs ----------
Question questions[MAX_QUESTIONS];  int qCount = 0;
Player players[MAX_PLAYERS];        int pCount = 0;
GameResult history[MAX_HISTORY];    int hCount = 0;

// One logged-in player (and the quiz he is playing right now)
struct Session {
    string token, username;
    bool inGame;
    string category;
    int level, total, current, score, streak, correctCount, answeredCount;
    int picked[QUESTIONS_PER_GAME];
    bool used5050;
};
Session sessions[MAX_SESSIONS];
int sCount = 0;

// ---------- Small helpers ----------
string urlDecode(const string &s) {
    string r;
    for (size_t i = 0; i < s.size(); i++) {
        if (s[i] == '+') r += ' ';
        else if (s[i] == '%' && i + 2 < s.size()) {
            r += (char)strtol(s.substr(i + 1, 2).c_str(), NULL, 16);
            i += 2;
        } else r += s[i];
    }
    return r;
}

// Reads one value from a body like "username=maria&password=1234"
string getParam(const string &body, const string &key) {
    string search = key + "=";
    size_t pos = 0;
    while (pos < body.size()) {
        size_t amp = body.find('&', pos);
        if (amp == string::npos) amp = body.size();
        string pair = body.substr(pos, amp - pos);
        if (pair.compare(0, search.size(), search) == 0)
            return urlDecode(pair.substr(search.size()));
        pos = amp + 1;
    }
    return "";
}

string jsonEscape(const string &s) {
    string r;
    for (size_t i = 0; i < s.size(); i++) {
        char c = s[i];
        if (c == '"') r += "\\\"";
        else if (c == '\\') r += "\\\\";
        else if (c == '\n') r += "\\n";
        else if (c == '\r') r += "";
        else r += c;
    }
    return r;
}

string jsonMsg(bool ok, const string &msg) {
    return string("{\"ok\":") + (ok ? "true" : "false") + ",\"message\":\"" + jsonEscape(msg) + "\"}";
}
string boolStr(bool b) { return b ? "true" : "false"; }

string readFile(const string &name) {
    ifstream f(name.c_str(), ios::binary);
    if (!f) return "";
    string all, line;
    while (getline(f, line)) all += line + "\n";
    return all;
}

string cleanText(string s) {                 // '|' would break our data files
    for (size_t i = 0; i < s.size(); i++) if (s[i] == '|') s[i] = '-';
    return s;
}

bool validText(const string &s) {
    if (s.empty() || s.length() > 15) return false;
    for (size_t i = 0; i < s.size(); i++) if (s[i] == ' ' || s[i] == '|') return false;
    return true;
}

int findPlayer(const string &name) {
    for (int i = 0; i < pCount; i++) if (players[i].username == name) return i;
    return -1;
}
int findSession(const string &token) {
    if (token.empty()) return -1;
    for (int i = 0; i < sCount; i++) if (sessions[i].token == token) return i;
    return -1;
}
int findQuestion(int id) {
    for (int i = 0; i < qCount; i++) if (questions[i].id == id) return i;
    return -1;
}
bool validCategory(const string &c) {
    for (int i = 0; i < NUM_CATEGORIES; i++) if (CATEGORIES[i] == c) return true;
    return false;
}
string makeToken() {
    string chars = "abcdefghijklmnopqrstuvwxyz0123456789", t;
    for (int i = 0; i < 16; i++) t += chars[rand() % chars.size()];
    return t;
}

string questionJson(const Question &q, bool withAnswer) {
    string j = "{";
    if (withAnswer) {
        j += "\"id\":" + to_string(q.id) + ",\"category\":\"" + jsonEscape(q.category) +
             "\",\"level\":" + to_string(q.level) + ",";
    }
    j += "\"text\":\"" + jsonEscape(q.text) + "\",\"options\":[";
    for (int i = 0; i < 4; i++) {
        j += "\"" + jsonEscape(q.options[i]) + "\"";
        if (i < 3) j += ",";
    }
    j += "]";
    if (withAnswer) j += ",\"correct\":" + to_string(q.correct);
    return j + "}";
}

string profileJson(const Player &p) {
    int acc = (p.totalAnswered > 0) ? (p.totalCorrect * 100) / p.totalAnswered : 0;
    return "{\"ok\":true,\"username\":\"" + jsonEscape(p.username) + "\",\"totalGames\":" + to_string(p.totalGames) +
           ",\"bestScore\":" + to_string(p.bestScore) + ",\"accuracy\":" + to_string(acc) +
           ",\"totalCorrect\":" + to_string(p.totalCorrect) + ",\"totalAnswered\":" + to_string(p.totalAnswered) +
           ",\"xp\":" + to_string(p.xp) + ",\"badge\":\"" + getBadge(p.xp) + "\",\"unlockedLevel\":" +
           to_string(p.unlockedLevel) + "}";
}

// ---------- API: player ----------
string apiRegister(const string &b) {
    string name = getParam(b, "username"), pass = getParam(b, "password");
    if (!validText(name)) return jsonMsg(false, "Invalid username (max 15 characters, no spaces).");
    if (findPlayer(name) != -1) return jsonMsg(false, "That username is already taken.");
    if (!validText(pass) || pass.length() < 4) return jsonMsg(false, "Password must be 4 to 15 characters, no spaces.");
    if (pCount >= MAX_PLAYERS) return jsonMsg(false, "Player limit reached.");

    Player n;
    n.username = name; n.password = pass;
    n.totalGames = 0; n.bestScore = 0; n.totalCorrect = 0;
    n.totalAnswered = 0; n.xp = 0; n.unlockedLevel = 1;
    players[pCount++] = n;
    savePlayers(players, pCount);
    return jsonMsg(true, "Registered successfully. Please login.");
}

string apiLogin(const string &b) {
    string name = getParam(b, "username"), pass = getParam(b, "password");
    int idx = findPlayer(name);
    if (idx == -1 || players[idx].password != pass) return jsonMsg(false, "Wrong username or password.");

    if (sCount >= MAX_SESSIONS) {                 // full: drop the oldest session
        for (int i = 0; i < sCount - 1; i++) sessions[i] = sessions[i + 1];
        sCount--;
    }
    Session s;
    s.token = makeToken(); s.username = name; s.inGame = false;
    s.level = 1; s.total = 0; s.current = 0; s.score = 0; s.streak = 0;
    s.correctCount = 0; s.answeredCount = 0; s.used5050 = false;
    sessions[sCount++] = s;
    return "{\"ok\":true,\"token\":\"" + s.token + "\",\"username\":\"" + jsonEscape(name) + "\"}";
}

string apiProfile(const string &b) {
    int si = findSession(getParam(b, "token"));
    if (si == -1) return jsonMsg(false, "Please login again.");
    return profileJson(players[findPlayer(sessions[si].username)]);
}

string apiInfo() {
    string j = "{\"ok\":true,\"categories\":[";
    for (int i = 0; i < NUM_CATEGORIES; i++) {
        j += "\"" + CATEGORIES[i] + "\"";
        if (i < NUM_CATEGORIES - 1) j += ",";
    }
    return j + "],\"levels\":[\"Easy\",\"Medium\",\"Hard\"],\"timeLimit\":" + to_string(TIME_LIMIT_S) +
           ",\"extraTime\":" + to_string(EXTRA_S) + "}";
}

// ---------- API: playing a quiz ----------
string apiStart(const string &b) {
    int si = findSession(getParam(b, "token"));
    if (si == -1) return jsonMsg(false, "Please login again.");
    Session &s = sessions[si];
    Player &p = players[findPlayer(s.username)];

    string category = getParam(b, "category");
    int level = atoi(getParam(b, "level").c_str());
    if (!validCategory(category) || level < 1 || level > 3) return jsonMsg(false, "Invalid category or level.");
    if (level > p.unlockedLevel) return jsonMsg(false, "That level is locked.");

    int found = pickRandomQuestions(questions, qCount, category, level, s.picked, QUESTIONS_PER_GAME);
    if (found == 0) return jsonMsg(false, "No questions available for this category and level.");

    s.inGame = true; s.category = category; s.level = level; s.total = found;
    s.current = 0; s.score = 0; s.streak = 0; s.correctCount = 0; s.answeredCount = 0; s.used5050 = false;

    string j = "{\"ok\":true,\"total\":" + to_string(found) + ",\"questions\":[";
    for (int i = 0; i < found; i++) {
        j += questionJson(questions[s.picked[i]], false);    // do NOT send the correct answer
        if (i < found - 1) j += ",";
    }
    return j + "]}";
}

string apiFifty(const string &b) {                     // 50/50 lifeline
    int si = findSession(getParam(b, "token"));
    if (si == -1 || !sessions[si].inGame) return jsonMsg(false, "No game in progress.");
    Session &s = sessions[si];
    if (s.used5050) return jsonMsg(false, "50/50 already used.");
    if (s.current >= s.total) return jsonMsg(false, "No question left.");
    s.used5050 = true;
    Question &q = questions[s.picked[s.current]];
    int keep = useFiftyFifty(q);                       // from engine.cpp
    return "{\"ok\":true,\"keep\":[" + to_string(q.correct) + "," + to_string(keep) + "]}";
}

string apiAnswer(const string &b) {
    int si = findSession(getParam(b, "token"));
    if (si == -1 || !sessions[si].inGame) return jsonMsg(false, "No game in progress.");
    Session &s = sessions[si];
    if (s.current >= s.total) return jsonMsg(false, "Quiz already finished.");
    Player &p = players[findPlayer(s.username)];
    Question &q = questions[s.picked[s.current]];

    int choice = atoi(getParam(b, "choice").c_str());    // -1 means skip
    double seconds = atof(getParam(b, "seconds").c_str());
    bool extra = (getParam(b, "extra") == "1");

    bool skipped = (choice == -1);
    bool correct = false, inTime = true;
    int points = 0;

    if (!skipped) {
        int limit = TIME_LIMIT_S + (extra ? EXTRA_S : 0);
        inTime = (seconds <= limit);
        correct = inTime && (choice == q.correct);
        s.answeredCount++;
        p.totalAnswered++;
        if (correct) {
            s.streak++;
            s.correctCount++;
            p.totalCorrect++;
            points = calculateScore(true, seconds, s.streak);   // from engine.cpp
            s.score += points;
        } else {
            s.streak = 0;
        }
    }
    s.current++;

    return "{\"ok\":true,\"skipped\":" + boolStr(skipped) + ",\"correct\":" + boolStr(correct) +
           ",\"timeUp\":" + boolStr(!inTime) + ",\"correctIndex\":" + to_string(q.correct) +
           ",\"points\":" + to_string(points) + ",\"score\":" + to_string(s.score) +
           ",\"streak\":" + to_string(s.streak) + ",\"done\":" + boolStr(s.current >= s.total) + "}";
}

string apiFinish(const string &b) {
    int si = findSession(getParam(b, "token"));
    if (si == -1 || !sessions[si].inGame) return jsonMsg(false, "No game in progress.");
    Session &s = sessions[si];
    Player &p = players[findPlayer(s.username)];
    s.inGame = false;

    string oldBadge = getBadge(p.xp);
    int oldLevel = p.unlockedLevel;

    p.totalGames++;
    if (s.score > p.bestScore) p.bestScore = s.score;
    addXP(p, s.score);                                  // from rewards.cpp
    unlockNextLevel(p, s.level, s.score);               // from rewards.cpp

    GameResult r;
    r.username = s.username; r.category = s.category; r.level = s.level; r.score = s.score;
    if (hCount >= MAX_HISTORY) {
        for (int i = 0; i < hCount - 1; i++) history[i] = history[i + 1];
        hCount--;
    }
    history[hCount++] = r;
    savePlayers(players, pCount);
    saveHistory(history, hCount);

    string newBadge = getBadge(p.xp);
    return "{\"ok\":true,\"score\":" + to_string(s.score) + ",\"correct\":" + to_string(s.correctCount) +
           ",\"answered\":" + to_string(s.answeredCount) + ",\"xp\":" + to_string(p.xp) +
           ",\"badge\":\"" + newBadge + "\",\"newBadge\":" + boolStr(oldBadge != newBadge) +
           ",\"unlockedLevel\":" + to_string(p.unlockedLevel) +
           ",\"levelUnlocked\":" + boolStr(p.unlockedLevel > oldLevel) + "}";
}

// ---------- API: leaderboards ----------
string apiLeaderboard() {
    int order[MAX_PLAYERS];
    for (int i = 0; i < pCount; i++) order[i] = i;
    for (int i = 0; i < pCount - 1; i++) {                   // selection sort, highest first
        int m = i;
        for (int j = i + 1; j < pCount; j++)
            if (players[order[j]].bestScore > players[order[m]].bestScore) m = j;
        int t = order[i]; order[i] = order[m]; order[m] = t;
    }
    int show = (pCount < 10) ? pCount : 10;
    string j = "{\"ok\":true,\"players\":[";
    for (int i = 0; i < show; i++) {
        Player &p = players[order[i]];
        j += "{\"rank\":" + to_string(i + 1) + ",\"username\":\"" + jsonEscape(p.username) +
             "\",\"best\":" + to_string(p.bestScore) + ",\"badge\":\"" + getBadge(p.xp) + "\"}";
        if (i < show - 1) j += ",";
    }
    return j + "]}";
}

string apiCategoryBoard(const string &b) {
    string category = getParam(b, "category");
    string names[MAX_PLAYERS]; int best[MAX_PLAYERS]; int n = 0;
    for (int i = 0; i < hCount; i++) {
        if (history[i].category != category) continue;
        int pos = -1;
        for (int k = 0; k < n; k++) if (names[k] == history[i].username) pos = k;
        if (pos == -1 && n < MAX_PLAYERS) { names[n] = history[i].username; best[n] = history[i].score; n++; }
        else if (pos != -1 && history[i].score > best[pos]) best[pos] = history[i].score;
    }
    for (int i = 0; i < n - 1; i++) {
        int m = i;
        for (int j = i + 1; j < n; j++) if (best[j] > best[m]) m = j;
        int tb = best[i]; best[i] = best[m]; best[m] = tb;
        string tn = names[i]; names[i] = names[m]; names[m] = tn;
    }
    int show = (n < 10) ? n : 10;
    string j = "{\"ok\":true,\"players\":[";
    for (int i = 0; i < show; i++) {
        j += "{\"rank\":" + to_string(i + 1) + ",\"username\":\"" + jsonEscape(names[i]) +
             "\",\"best\":" + to_string(best[i]) + "}";
        if (i < show - 1) j += ",";
    }
    return j + "]}";
}

// ---------- API: admin (every request carries the admin password) ----------
string apiAdmin(const string &path, const string &b) {
    if (getParam(b, "password") != ADMIN_PASS) return jsonMsg(false, "Wrong admin password.");

    if (path == "/api/admin/check") return jsonMsg(true, "Welcome, admin.");

    if (path == "/api/admin/list") {
        string j = "{\"ok\":true,\"questions\":[";
        for (int i = 0; i < qCount; i++) {
            j += questionJson(questions[i], true);
            if (i < qCount - 1) j += ",";
        }
        return j + "]}";
    }

    if (path == "/api/admin/delete") {
        int pos = findQuestion(atoi(getParam(b, "id").c_str()));
        if (pos == -1) return jsonMsg(false, "No question with that ID.");
        for (int i = pos; i < qCount - 1; i++) questions[i] = questions[i + 1];
        qCount--;
        saveQuestions(questions, qCount);
        return jsonMsg(true, "Question deleted.");
    }

    if (path == "/api/admin/add" || path == "/api/admin/edit") {
        bool adding = (path == "/api/admin/add");
        Question q;
        q.category = getParam(b, "category");
        q.level = atoi(getParam(b, "level").c_str());
        q.text = cleanText(getParam(b, "text"));
        for (int i = 0; i < 4; i++) q.options[i] = cleanText(getParam(b, "o" + to_string(i + 1)));
        q.correct = atoi(getParam(b, "correct").c_str()) - 1;     // form sends 1 to 4

        bool ok = validCategory(q.category) && q.level >= 1 && q.level <= 3 &&
                  !q.text.empty() && q.correct >= 0 && q.correct <= 3;
        for (int i = 0; i < 4; i++) if (q.options[i].empty()) ok = false;
        if (!ok) return jsonMsg(false, "Please fill all fields correctly.");

        if (adding) {
            if (qCount >= MAX_QUESTIONS) return jsonMsg(false, "Question bank is full.");
            int maxId = 0;
            for (int i = 0; i < qCount; i++) if (questions[i].id > maxId) maxId = questions[i].id;
            q.id = maxId + 1;
            questions[qCount++] = q;
        } else {
            int pos = findQuestion(atoi(getParam(b, "id").c_str()));
            if (pos == -1) return jsonMsg(false, "No question with that ID.");
            q.id = questions[pos].id;
            questions[pos] = q;
        }
        saveQuestions(questions, qCount);
        return jsonMsg(true, adding ? "Question added." : "Question updated.");
    }
    return jsonMsg(false, "Unknown admin action.");
}

// ---------- Router: which function answers which address ----------
string handleApi(const string &path, const string &b) {
    if (path == "/api/info")        return apiInfo();
    if (path == "/api/register")    return apiRegister(b);
    if (path == "/api/login")       return apiLogin(b);
    if (path == "/api/profile")     return apiProfile(b);
    if (path == "/api/start")       return apiStart(b);
    if (path == "/api/fifty")       return apiFifty(b);
    if (path == "/api/answer")      return apiAnswer(b);
    if (path == "/api/finish")      return apiFinish(b);
    if (path == "/api/leaderboard") return apiLeaderboard();
    if (path == "/api/catboard")    return apiCategoryBoard(b);
    if (path.compare(0, 11, "/api/admin/") == 0) return apiAdmin(path, b);
    return jsonMsg(false, "Unknown request.");
}

// ---------- HTTP part ----------
void sendResponse(sock_t client, int code, const string &type, const string &body) {
    string status = (code == 200) ? "200 OK" : "404 Not Found";
    string head = "HTTP/1.1 " + status + "\r\nContent-Type: " + type +
                  "; charset=utf-8\r\nContent-Length: " + to_string(body.size()) +
                  "\r\nConnection: close\r\n\r\n";
    string all = head + body;
    size_t sent = 0;
    while (sent < all.size()) {
        int n = send(client, all.c_str() + sent, (int)(all.size() - sent), 0);
        if (n <= 0) break;
        sent += n;
    }
}

void handleClient(sock_t client) {
    string req;
    char buf[4096];
    while (req.find("\r\n\r\n") == string::npos) {           // read until the headers end
        int n = recv(client, buf, sizeof(buf), 0);
        if (n <= 0) return;
        req.append(buf, n);
        if (req.size() > 200000) return;
    }
    size_t hend = req.find("\r\n\r\n");
    string head = req.substr(0, hend);
    string body = req.substr(hend + 4);

    size_t sp1 = head.find(' '), sp2 = head.find(' ', sp1 + 1);
    if (sp1 == string::npos || sp2 == string::npos) return;
    string method = head.substr(0, sp1);
    string path = head.substr(sp1 + 1, sp2 - sp1 - 1);
    size_t q = path.find('?');
    if (q != string::npos) path = path.substr(0, q);

    string lower = head;
    for (size_t i = 0; i < lower.size(); i++) lower[i] = tolower(lower[i]);
    size_t cl = lower.find("content-length:");
    int len = (cl != string::npos) ? atoi(head.c_str() + cl + 15) : 0;
    while ((int)body.size() < len) {                          // read the rest of the body
        int n = recv(client, buf, sizeof(buf), 0);
        if (n <= 0) break;
        body.append(buf, n);
    }

    if (method == "GET" && (path == "/" || path == "/index.html")) {
        string page = readFile("index.html");
        if (page.empty()) sendResponse(client, 404, "text/plain", "index.html not found. Keep it in the same folder as the program.");
        else sendResponse(client, 200, "text/html", page);
    } else if (method == "POST" && path.compare(0, 5, "/api/") == 0) {
        sendResponse(client, 200, "application/json", handleApi(path, body));
    } else {
        sendResponse(client, 404, "text/plain", "Not found");
    }
}

int main() { 
#ifndef _WIN32
    signal(SIGPIPE, SIG_IGN);
#endif
    srand(time(0));
    srand(time(0));
    loadQuestions(questions, qCount);
    loadPlayers(players, pCount);
    loadHistory(history, hCount);

#ifdef _WIN32
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);
#endif

    sock_t server = socket(AF_INET, SOCK_STREAM, 0);
    int yes = 1;
    setsockopt(server, SOL_SOCKET, SO_REUSEADDR, (const char *)&yes, sizeof(yes));

    // On a hosting site the PORT environment variable is set and the whole internet must reach us.
    const char *envPort = getenv("PORT");
    bool hosted = (envPort != NULL);
    if (hosted) PORT = atoi(envPort);

    sockaddr_in addr;
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = hosted ? htonl(INADDR_ANY)           // hosted: anyone can connect
                                  : htonl(INADDR_LOOPBACK);     // local: only this computer
    addr.sin_port = htons(PORT);
    for (int i = 0; i < 8; i++) addr.sin_zero[i] = 0;

    if (bind(server, (sockaddr *)&addr, sizeof(addr)) < 0 || listen(server, 10) < 0) {
        cout << "Could not start the server. Is port " << PORT << " already in use?\n";
        return 1;
    }

    cout << "QuizMaster server is running.\n";
    cout << "Open this in your browser:  http://localhost:" << PORT << "\n";
    cout << "Keep this window open. Close it to stop the server.\n";
#ifdef _WIN32
    if (!hosted) system(("start http://localhost:" + to_string(PORT)).c_str());
#endif

    while (true) {                                       // handle one browser request at a time
        sock_t client = accept(server, NULL, NULL);
        if (client == (sock_t)-1) continue;   // accept failed

        // If a browser opens a connection and sends nothing, do not wait forever (5 seconds).
#ifdef _WIN32
        DWORD ms = 5000;
        setsockopt(client, SOL_SOCKET, SO_RCVTIMEO, (const char *)&ms, sizeof(ms));
#else
        timeval tv; tv.tv_sec = 5; tv.tv_usec = 0;
        setsockopt(client, SOL_SOCKET, SO_RCVTIMEO, (const char *)&tv, sizeof(tv));
#endif
        handleClient(client);
        CLOSE_SOCKET(client);
    }
    return 0;
}
