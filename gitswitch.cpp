// gitswitch: switch between GitHub accounts and commit with any of them.
// Build:  g++ -std=c++17 -O2 -o gitswitch gitswitch.cpp
#include <algorithm>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#ifdef _WIN32
  #ifndef NOMINMAX
    #define NOMINMAX
  #endif
  #include <windows.h>
  #include <conio.h>
#else
  #include <sys/wait.h>
  #include <termios.h>
  #include <unistd.h>
#endif

namespace fs = std::filesystem;
using std::string;
using std::vector;

struct Account {
    string label, name, email, ghUser, sshKey;   // sshKey empty => HTTPS
};

// ---------- platform helpers ----------
#ifdef _WIN32
static std::wstring widen(const string& s) {
    if (s.empty()) return L"";
    int n = MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), nullptr, 0);
    std::wstring w(n, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), &w[0], n);
    return w;
}
static string narrow(const std::wstring& w) {
    if (w.empty()) return "";
    int n = WideCharToMultiByte(CP_UTF8, 0, w.data(), (int)w.size(), nullptr, 0, nullptr, nullptr);
    string s(n, '\0');
    WideCharToMultiByte(CP_UTF8, 0, w.data(), (int)w.size(), &s[0], n, nullptr, nullptr);
    return s;
}
// Standard Windows argument quoting.
static std::wstring quoteArg(const std::wstring& a) {
    std::wstring out = L"\"";
    size_t slashes = 0;
    for (wchar_t c : a) {
        if (c == L'\\') { ++slashes; continue; }
        if (c == L'"') out.append(slashes * 2 + 1, L'\\');
        else out.append(slashes, L'\\');
        slashes = 0;
        out += c;
    }
    out.append(slashes * 2, L'\\');
    return out + L"\"";
}
#endif

// Runs git without a shell, so user input is never interpreted as a command.
static int git(const vector<string>& args, bool quiet = false) {
    std::cout.flush();
#ifdef _WIN32
    std::wstring cmd = L"git";
    for (const auto& a : args) cmd += L" " + quoteArg(widen(a));
    STARTUPINFOW si{};
    si.cb = sizeof(si);
    HANDLE nul = INVALID_HANDLE_VALUE;
    if (quiet) {
        SECURITY_ATTRIBUTES sa{sizeof(sa), nullptr, TRUE};
        nul = CreateFileW(L"NUL", GENERIC_WRITE, FILE_SHARE_WRITE, &sa, OPEN_EXISTING, 0, nullptr);
        si.dwFlags = STARTF_USESTDHANDLES;
        si.hStdInput = GetStdHandle(STD_INPUT_HANDLE);
        si.hStdOutput = si.hStdError = nul;
    }
    PROCESS_INFORMATION pi{};
    BOOL ok = CreateProcessW(nullptr, &cmd[0], nullptr, nullptr, TRUE, 0, nullptr, nullptr, &si, &pi);
    if (nul != INVALID_HANDLE_VALUE) CloseHandle(nul);
    if (!ok) return 127;
    WaitForSingleObject(pi.hProcess, INFINITE);
    DWORD code = 1;
    GetExitCodeProcess(pi.hProcess, &code);
    CloseHandle(pi.hProcess);
    CloseHandle(pi.hThread);
    return (int)code;
#else
    pid_t pid = fork();
    if (pid < 0) return 127;
    if (pid == 0) {
        if (quiet && (!freopen("/dev/null", "w", stdout) || !freopen("/dev/null", "w", stderr))) _exit(127);
        vector<char*> argv{const_cast<char*>("git")};
        for (const auto& a : args) argv.push_back(const_cast<char*>(a.c_str()));
        argv.push_back(nullptr);
        execvp("git", argv.data());
        _exit(127);
    }
    int status = 0;
    waitpid(pid, &status, 0);
    return WIFEXITED(status) ? WEXITSTATUS(status) : 1;
#endif
}

static string readLine(const string& prompt) {
    std::cout << prompt << std::flush;
#ifdef _WIN32
    HANDLE in = GetStdHandle(STD_INPUT_HANDLE);
    DWORD mode, n = 0;
    if (GetConsoleMode(in, &mode)) {           // Unicode (Persian) input
        wchar_t buf[2048];
        if (!ReadConsoleW(in, buf, 2048, &n, nullptr)) std::exit(0);
        std::wstring w(buf, n);
        while (!w.empty() && (w.back() == L'\n' || w.back() == L'\r')) w.pop_back();
        return narrow(w);
    }
#endif
    string s;
    if (!std::getline(std::cin, s)) std::exit(0);
    std::replace(s.begin(), s.end(), '\t', ' ');
    return s;
}

static bool confirm(const string& q) {
    string a = readLine(q + " (y/n): ");
    return !a.empty() && (a[0] == 'y' || a[0] == 'Y');
}

enum Key { UP, DOWN, ENTER, ESC, OTHER };

static Key readKey() {
#ifdef _WIN32
    wint_t c = _getwch();
    if (c == 0 || c == 224) {
        c = _getwch();
        return c == 72 ? UP : c == 80 ? DOWN : OTHER;
    }
    if (c == 13) return ENTER;
    if (c == 27 || c == 'q') return ESC;
    if (c == 'k') return UP;
    if (c == 'j') return DOWN;
    return OTHER;
#else
    termios old{};
    if (tcgetattr(STDIN_FILENO, &old) != 0) std::exit(1);   // needs a terminal
    termios raw = old;
    raw.c_lflag &= ~(ICANON | ECHO);
    raw.c_cc[VMIN] = 1;
    raw.c_cc[VTIME] = 0;
    tcsetattr(STDIN_FILENO, TCSANOW, &raw);
    Key k = OTHER;
    char c = 0;
    if (read(STDIN_FILENO, &c, 1) != 1) k = ESC;
    else if (c == '\n' || c == '\r') k = ENTER;
    else if (c == 'q') k = ESC;
    else if (c == 'k') k = UP;
    else if (c == 'j') k = DOWN;
    else if (c == 27) {
        raw.c_cc[VMIN] = 0;
        raw.c_cc[VTIME] = 1;
        tcsetattr(STDIN_FILENO, TCSANOW, &raw);
        char seq[2] = {0, 0};
        if (read(STDIN_FILENO, &seq[0], 1) != 1) k = ESC;
        else if (read(STDIN_FILENO, &seq[1], 1) == 1)
            k = seq[1] == 'A' ? UP : seq[1] == 'B' ? DOWN : OTHER;
    }
    tcsetattr(STDIN_FILENO, TCSANOW, &old);
    return k;
#endif
}

// Returns the chosen index, or -1 for Esc / q.
static int menu(const string& title, const vector<string>& items) {
    int sel = 0, n = (int)items.size();
    while (true) {
        std::cout << "\033[2J\033[H" << title << "\n\n";
        for (int i = 0; i < n; ++i)
            std::cout << (i == sel ? "\033[7m > " : "   ") << items[i] << "\033[0m\n";
        std::cout << "\n[Up/Down] move   [Enter] select   [q] back\n" << std::flush;
        switch (readKey()) {
            case UP:    sel = (sel + n - 1) % n; break;
            case DOWN:  sel = (sel + 1) % n; break;
            case ENTER: std::cout << "\n"; return sel;
            case ESC:   return -1;
            default:    break;
        }
    }
}

static void waitEnter() { readLine("\nPress Enter to continue..."); }

// ---------- account storage ----------
static fs::path homeDir() {
#ifdef _WIN32
    const wchar_t* h = _wgetenv(L"USERPROFILE");
#else
    const char* h = std::getenv("HOME");
#endif
    return h ? fs::path(h) : fs::current_path();
}
static fs::path configFile() { return homeDir() / ".gitswitch_accounts"; }

static vector<Account> load() {
    vector<Account> list;
    std::ifstream f(configFile());
    string line;
    while (std::getline(f, line)) {
        std::stringstream ss(line);
        Account a;
        std::getline(ss, a.label, '\t');
        std::getline(ss, a.name, '\t');
        std::getline(ss, a.email, '\t');
        std::getline(ss, a.ghUser, '\t');
        std::getline(ss, a.sshKey, '\t');
        if (!a.label.empty() && !a.email.empty()) list.push_back(a);
    }
    return list;
}

static bool save(const vector<Account>& list) {
    std::ofstream f(configFile(), std::ios::trunc);
    for (const auto& a : list)
        f << a.label << '\t' << a.name << '\t' << a.email << '\t'
          << a.ghUser << '\t' << a.sshKey << '\n';
    return (bool)f.flush();
}

static int pickAccount(const vector<Account>& list, const string& title) {
    if (list.empty()) {
        std::cout << "No accounts yet. Add one first.\n";
        waitEnter();
        return -1;
    }
    vector<string> items;
    for (const auto& a : list)
        items.push_back(a.label + "  <" + a.email + ">" + (a.sshKey.empty() ? "  [HTTPS]" : "  [SSH]"));
    return menu(title, items);
}

// ---------- git actions ----------
static bool inRepo() { return git({"rev-parse", "--git-dir"}, true) == 0; }

// ssh command is parsed by a shell inside git, so single-quote the key path.
static string sshCommand(string key) {
    if (key.rfind("~", 0) == 0) key = homeDir().u8string() + key.substr(1);
    std::replace(key.begin(), key.end(), '\\', '/');
    string q = "'";
    for (char c : key) q += (c == '\'') ? string("'\\''") : string(1, c);
    return "ssh -i " + q + "' -o IdentitiesOnly=yes";
}

static bool apply(const Account& a, const string& scope) {
    bool ok = git({"config", scope, "user.name", a.name}) == 0;
    ok = ok && git({"config", scope, "user.email", a.email}) == 0;
    if (!a.sshKey.empty())
        ok = ok && git({"config", scope, "core.sshCommand", sshCommand(a.sshKey)}) == 0;
    else
        git({"config", scope, "--unset", "core.sshCommand"}, true);
    const string cred = "credential.https://github.com.username";
    if (!a.ghUser.empty())
        ok = ok && git({"config", scope, cred, a.ghUser}) == 0;
    else
        git({"config", scope, "--unset", cred}, true);
    return ok;
}

static void switchAccount(const vector<Account>& list) {
    int i = pickAccount(list, "Switch to which account?");
    if (i < 0) return;
    int s = menu("Apply where?", {"This repository only", "Global (default for all repositories)"});
    if (s < 0) return;
    if (s == 0 && !inRepo()) std::cout << "This folder is not a git repository.\n";
    else if (apply(list[i], s == 0 ? "--local" : "--global"))
        std::cout << "Active account: " << list[i].label << "\n";
    else std::cout << "git config failed.\n";
    waitEnter();
}

static void commit(const vector<Account>& list) {
    if (!inRepo()) {
        std::cout << "Run gitswitch inside a git repository.\n";
        waitEnter();
        return;
    }
    int i = pickAccount(list, "Commit with which account?");
    if (i < 0) return;
    if (!apply(list[i], "--local")) { std::cout << "git config failed.\n"; waitEnter(); return; }

    std::cout << "\n";
    git({"status", "--short"});
    if (confirm("\nStage ALL changes (git add -A)?") && git({"add", "-A"}) != 0) { waitEnter(); return; }
    if (git({"diff", "--cached", "--quiet"}) == 0) {
        std::cout << "Nothing is staged.\n";
        waitEnter();
        return;
    }
    string msg = readLine("Commit message: ");
    if (msg.empty()) { std::cout << "Cancelled.\n"; waitEnter(); return; }

    if (git({"commit", "-m", msg}) == 0 && confirm("\nPush now?")) {
        if (git({"push"}) != 0)
            std::cout << "Push failed. For a new branch: git push -u origin <branch>\n";
    }
    waitEnter();
}

static void addAccount(vector<Account>& list) {
    Account a;
    a.label  = readLine("Label (e.g. personal, uni): ");
    a.name   = readLine("Commit author name: ");
    a.email  = readLine("GitHub email: ");
    a.ghUser = readLine("GitHub username: ");
    a.sshKey = readLine("SSH private key path (empty = HTTPS): ");
    if (a.label.empty() || a.name.empty() || a.email.empty())
        std::cout << "Label, name and email are required.\n";
    else {
        list.push_back(a);
        std::cout << (save(list) ? "Saved.\n" : "Could not write the config file.\n");
    }
    waitEnter();
}

static void removeAccount(vector<Account>& list) {
    int i = pickAccount(list, "Remove which account?");
    if (i < 0 || !confirm("Remove " + list[i].label + "?")) return;
    list.erase(list.begin() + i);
    if (!save(list)) { std::cout << "Could not write the config file.\n"; waitEnter(); }
}

int main() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    HANDLE out = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD mode = 0;
    if (GetConsoleMode(out, &mode))
        SetConsoleMode(out, mode | 0x0004);   // enable ANSI escape codes
#endif
    if (git({"--version"}, true) != 0) {
        std::cerr << "git was not found in PATH.\n";
        return 1;
    }
    vector<Account> list = load();
    while (true) {
        int c = menu("=== GitSwitch ===", {"Commit with an account", "Switch account",
                     "Add account", "Remove account", "Show current identity", "Exit"});
        if (c == 0) commit(list);
        else if (c == 1) switchAccount(list);
        else if (c == 2) addAccount(list);
        else if (c == 3) removeAccount(list);
        else if (c == 4) {
            std::cout << "Name:  "; git({"config", "user.name"});
            std::cout << "Email: "; git({"config", "user.email"});
            waitEnter();
        } else return 0;
    }
}
