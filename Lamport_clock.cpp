#include <bits/stdc++.h>
using namespace std;

struct Action {
    string kind;
    string target;
    string content;
    int lineNo;
};

struct Node {
    string name;
    int clock = 0;
    size_t nextOp = 0;
    vector<Action> actions;
};

struct PendingMsg {
    string src, dest, msg;
    int sendTime;
    int id;
};

static string trim(const string &txt) {
    size_t start = txt.find_first_not_of(" \t\r\n");
    if (start == string::npos) return "";
    size_t end = txt.find_last_not_of(" \t\r\n");
    return txt.substr(start, end - start + 1);
}

static bool isValidProc(const string &p) {
    if (p.size() < 2 || p[0] != 'p') return false;
    for (size_t i = 1; i < p.size(); ++i)
        if (!isdigit((unsigned char)p[i])) return false;
    int n = stoi(p.substr(1));
    return n >= 1 && n <= 9;
}

static bool isAlphaNum(const string &s) {
    if (s.empty()) return false;
    for (char c : s)
        if (!isalnum((unsigned char)c)) return false;
    return true;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    vector<Node> nodes;
    unordered_map<string, int> indexByName;
    string line;
    int lineCount = 0;

    while (getline(cin, line)) {
        lineCount++;
        string current = trim(line);
        if (current.empty()) continue;

        stringstream ss(current);
        string tok;
        ss >> tok;

        if (tok != "begin") {
            cerr << "error: expected 'begin' at line " << lineCount << "\n";
            return 1;
        }

        string second;
        ss >> second;
        if (second != "process") {
            cerr << "error: invalid begin syntax at line " << lineCount << "\n";
            return 1;
        }

        string procName;
        if (!(ss >> procName)) {
            cerr << "error: missing process name at line " << lineCount << "\n";
            return 1;
        }
        if (!isValidProc(procName)) {
            cerr << "error: invalid process name '" << procName << "' at line " << lineCount << "\n";
            return 1;
        }
        if (indexByName.count(procName)) {
            cerr << "error: duplicate process name '" << procName << "' at line " << lineCount << "\n";
            return 1;
        }

        Node node;
        node.name = procName;

        while (getline(cin, line)) {
            lineCount++;
            string cmd = trim(line);
            if (cmd.empty()) continue;
            if (cmd.find("end process") != string::npos) break;

            stringstream ss2(cmd);
            Action act;
            act.lineNo = lineCount;

            if (!(ss2 >> act.kind)) {
                cerr << "error: malformed operation at line " << lineCount << "\n";
                return 1;
            }

            if (act.kind == "send" || act.kind == "recv") {
                if (!(ss2 >> act.target >> act.content)) {
                    cerr << "error: malformed " << act.kind << " at line " << lineCount << "\n";
                    return 1;
                }
                if (!isValidProc(act.target)) {
                    cerr << "error: invalid peer '" << act.target << "' at line " << lineCount << "\n";
                    return 1;
                }
                if (!isAlphaNum(act.content)) {
                    cerr << "error: invalid message '" << act.content << "' at line " << lineCount << "\n";
                    return 1;
                }
            } else if (act.kind == "print") {
                if (!(ss2 >> act.content)) {
                    cerr << "error: malformed print at line " << lineCount << "\n";
                    return 1;
                }
                if (!isAlphaNum(act.content)) {
                    cerr << "error: invalid print content '" << act.content << "' at line " << lineCount << "\n";
                    return 1;
                }
            } else {
                cerr << "error: unknown operation '" << act.kind << "' at line " << lineCount << "\n";
                return 1;
            }

            node.actions.push_back(move(act));
        }

        indexByName[node.name] = (int)nodes.size();
        nodes.push_back(move(node));
    }

    if (nodes.empty()) {
        cerr << "error: no processes found\n";
        return 1;
    }

    for (auto &n : nodes) {
        for (auto &a : n.actions) {
            if ((a.kind == "send" || a.kind == "recv") && !indexByName.count(a.target)) {
                cerr << "error: undefined peer '" << a.target
                     << "' referenced in " << n.name
                     << " at line " << a.lineNo << "\n";
                return 1;
            }
        }
    }

    unordered_map<string, deque<PendingMsg>> inbox;
    vector<string> logs;
    int msgCounter = 0;
    const int MAX_ITER = 20000;
    int iterations = 0;

    while (true) {
        bool progressed = false;
        bool finished = true;

        for (auto &proc : nodes) {
            if (proc.nextOp >= proc.actions.size()) continue;
            finished = false;
            Action &act = proc.actions[proc.nextOp];

            if (act.kind == "send") {
                proc.clock++;
                PendingMsg pkt{proc.name, act.target, act.content, proc.clock, ++msgCounter};
                string key = pkt.src + "#" + pkt.msg + "#" + pkt.dest;
                inbox[key].push_back(pkt);
                logs.push_back("sent " + proc.name + " " + pkt.msg + " " + pkt.dest + " (" + to_string(proc.clock) + ")");
                proc.nextOp++;
                progressed = true;
            } else if (act.kind == "recv") {
                string key = act.target + "#" + act.content + "#" + proc.name;
                if (inbox.count(key) && !inbox[key].empty()) {
                    PendingMsg pkt = inbox[key].front();
                    inbox[key].pop_front();
                    proc.clock = max(proc.clock, pkt.sendTime) + 1;
                    logs.push_back("received " + proc.name + " " + act.content + " " + act.target + " (" + to_string(proc.clock) + ")");
                    proc.nextOp++;
                    progressed = true;
                }
            } else if (act.kind == "print") {
                proc.clock++;
                logs.push_back("printed " + proc.name + " " + act.content + " (" + to_string(proc.clock) + ")");
                proc.nextOp++;
                progressed = true;
            }
        }

        if (!progressed) {
            if (!finished) {
                for (auto &l : logs) cout << l << "\n";
                cout << "system deadlocked\n";
                return 0;
            } else {
                break;
            }
        }

        if (++iterations > MAX_ITER) {
            cerr << "error: loop limit exceeded — aborting\n";
            return 1;
        }
    }

    for (auto &l : logs) cout << l << "\n";

    for (auto &kv : inbox) {
        for (auto &pkt : kv.second) {
            cout << "message " << pkt.msg << " (" << pkt.src << " -> " << pkt.dest << ") not delivered\n";
        }
    }

    return 0;
}
