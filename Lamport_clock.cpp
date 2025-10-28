#include <bits/stdc++.h>
using namespace std;


struct Op 
{
    string kind;     
    string peer;     
    string payload;  
    int line;       
};

struct Proc 
{
    string id;             
    int lamport = 0;       
    size_t pc = 0;         
    vector<Op> ops;
};

struct InFlight 
{
    string from, to, msg;
    int sendClock;
    int uid;
};

static string strip(const string &s) 
{
    size_t a = s.find_first_not_of(" \t\r\n");
    if (a == string::npos) return "";
    size_t b = s.find_last_not_of(" \t\r\n");
    return s.substr(a, b - a + 1);
}

static bool valid_proc(const string &p) 
{
    if (p.size() < 2 || p[0] != 'p') return false;
    for (size_t i = 1; i < p.size(); ++i) if (!isdigit((unsigned char)p[i])) return false;
    int n = stoi(p.substr(1));
    return n >= 1 && n <= 9; 
}

static bool alnum_str(const string &s) 
{
    if (s.empty()) return false;
    for (char c : s) if (!isalnum((unsigned char)c)) return false;
    return true;
}

int main() 
{
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    string raw;
    vector<Proc> procs;
    unordered_map<string,int> idxByName;
    int lineno = 0;

    
    while (true) 
    {
        if (!getline(cin, raw)) break;
        ++lineno;
        string line = strip(raw);
        if (line.empty()) continue;

        stringstream ss(line);
        string token;
        ss >> token;
        if (token != "begin") 
        {
            cerr << "error: unexpected_token - expected 'begin' at line " << lineno << "\n";
            return 1;
        }

        string word2;
        ss >> word2;
        if (word2 != "process") 
        {
            cerr << "error: invalid_begin_syntax - expected 'begin process <name>' at line " << lineno << "\n";
            return 1;
        }

        string pname;
        if (!(ss >> pname)) 
        {
            cerr << "error: missing_process_name - at line " << lineno << "\n";
            return 1;
        }
        if (!valid_proc(pname)) 
        {
            cerr << "error: invalid_process_name - '" << pname << "' at line " << lineno << "\n";
            return 1;
        }
        if (idxByName.count(pname)) 
        {
            cerr << "error: duplicate_process_name - '" << pname << "' at line " << lineno << "\n";
            return 1;
        }

        Proc P; P.id = pname;

      
        while (true) {
            if (!getline(cin, raw)) 
            {
                cerr << "error: unexpected_eof - while reading process " << pname << "\n";
                return 1;
            }
            ++lineno;
            string r = strip(raw);
            if (r.empty()) continue;
            if (r.find("end process") != string::npos) break;

            stringstream s2(r);
            Op op; op.line = lineno;
            if (!(s2 >> op.kind)) 
            {
                cerr << "error: malformed_operation - line " << lineno << "\n";
                return 1;
            }

            if (op.kind == "send" || op.kind == "recv") 
            {
                if (!(s2 >> op.peer >> op.payload)) {
                    cerr << "error: malformed_" << op.kind << " - expected '" << op.kind << " pN msg' at line " << lineno << "\n";
                    return 1;
                }
                if (!valid_proc(op.peer)) 
                {
                    cerr << "error: invalid_peer_name - '" << op.peer << "' at line " << lineno << "\n";
                    return 1;
                }
                if (!alnum_str(op.payload)) 
                {
                    cerr << "error: invalid_msg_name - '" << op.payload << "' at line " << lineno << "\n";
                    return 1;
                }
            } 
            else if (op.kind == "print") 
            {
                if (!(s2 >> op.payload)) 
                {
                    cerr << "error: malformed_print - expected 'print msg' at line " << lineno << "\n";
                    return 1;
                }
                if (!alnum_str(op.payload)) 
                {
                    cerr << "error: invalid_print_msg - '" << op.payload << "' at line " << lineno << "\n";
                    return 1;
                }
            } 
            else 
            {
                cerr << "error: unknown_operation - '" << op.kind << "' at line " << lineno << "\n";
                return 1;
            }
            P.ops.push_back(move(op));
        }

        idxByName[P.id] = (int)procs.size();
        procs.push_back(move(P));
    }

    if (procs.empty()) 
    {
        cerr << "error: no_processes_defined\n";
        return 1;
    }

   
    for (auto &p : procs) 
    {
        for (auto &op : p.ops) {
            if ((op.kind == "send" || op.kind == "recv") && !idxByName.count(op.peer)) 
            {
                cerr << "error: undefined_peer - '" << op.peer << "' referenced in " << p.id << " at line " << op.line << "\n";
                return 1;
            }
        }
    }

   
    
    unordered_map<string, deque<InFlight>> pool;
    vector<string> outlog;
    int uid_counter = 0;
    bool anyProgress = true;
    int steps = 0;
    const int MAX_STEPS = 20000;

    while (true) 
    {
        anyProgress = false;
        bool allDone = true;

        for (auto &pr : procs) 
        {
            if (pr.pc >= pr.ops.size()) continue;
            allDone = false;
            Op &op = pr.ops[pr.pc];

            if (op.kind == "send") 
            {
                pr.lamport++;
                InFlight m; m.from = pr.id; m.to = op.peer; m.msg = op.payload;
                m.sendClock = pr.lamport; m.uid = ++uid_counter;
                string key = m.from + "#" + m.msg + "#" + m.to;
                pool[key].push_back(m);
                outlog.push_back("sent " + pr.id + " " + m.msg + " " + m.to + " (" + to_string(pr.lamport) + ")");
                pr.pc++;
                anyProgress = true;
            }
            else if (op.kind == "recv") 
            {
                string key = op.peer + "#" + op.payload + "#" + pr.id;
                if (pool.count(key) && !pool[key].empty()) {
                    InFlight m = pool[key].front();
                    pool[key].pop_front();
                    pr.lamport = max(pr.lamport, m.sendClock) + 1;
                    outlog.push_back("received " + pr.id + " " + op.payload + " " + op.peer + " (" + to_string(pr.lamport) + ")");
                    pr.pc++;
                    anyProgress = true;
                } 
                else 
                {}
            }
            else if (op.kind == "print") 
            {
                pr.lamport++;
                outlog.push_back("printed " + pr.id + " " + op.payload + " (" + to_string(pr.lamport) + ")");
                pr.pc++;
                anyProgress = true;
            }
        }

        if (!anyProgress) 
        {
            if (!allDone) 
            {
                for (auto &l : outlog) cout << l << "\n";
                cout << "system deadlocked\n";
                return 0;
            } 
            else 
            {
                break; 
            }
        }

        if (++steps > MAX_STEPS) 
        {
            cerr << "error: simulation_limit_exceeded - aborting (possible infinite loop)\n";
            return 1;
        }
    }

    for (auto &l : outlog) cout << l << "\n";

    for (auto &kv : pool) 
    {
        for (auto &m : kv.second) 
        {
            cout << "message " << m.msg << " (" << m.from << " -> " << m.to << ") not delivered\n";
        }
    }

    return 0;
}
