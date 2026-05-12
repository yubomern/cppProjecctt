// AppCppMultiTask.cpp : Ce fichier contient la fonction 'main'. L'exécution du programme commence et se termine à cet endroit.
//

#include <iostream>
#include  <string>
#include <cstdio>
#include <cstring>


#include <iostream>
#include <thread>
#include <queue>
#include <mutex>
#include <condition_variable>
#include <functional>
#include <vector>

class ThreadPool {
private:
    std::vector<std::thread> workers;
    std::queue<std::function<void()>> tasks;

    std::mutex mtx;
    std::condition_variable cv;
    bool stop = false;

public:
    ThreadPool(size_t n) {
        for (size_t i = 0; i < n; ++i) {
            workers.emplace_back([this]() {
                while (true) {
                    std::function<void()> task;

                    {
                        std::unique_lock<std::mutex> lock(mtx);
                        cv.wait(lock, [this]() { return stop || !tasks.empty(); });

                        if (stop && tasks.empty()) return;

                        task = std::move(tasks.front());
                        tasks.pop();
                    }

                    task();
                }
                });
        }
    }

    void enqueue(std::function<void()> task) {
        {
            std::lock_guard<std::mutex> lock(mtx);
            tasks.push(task);
        }
        cv.notify_one();
    }

    ~ThreadPool() {
        {
            std::lock_guard<std::mutex> lock(mtx);
            stop = true;
        }
        cv.notify_all();
        for (auto& t : workers) t.join();
    }
};

template<typename T>
class SafeQueue {
private:
    std::queue<T> q;
    std::mutex mtx;

public:
    void enqueue(T val) {
        std::lock_guard<std::mutex> lock(mtx);
        q.push(val);
    }

    void pop() {
        std::lock_guard<std::mutex> lock(mtx);
        if (!q.empty()) q.pop();
    }

    T front() {
        std::lock_guard<std::mutex> lock(mtx);
        return q.front();
    }

    bool empty() {
        std::lock_guard<std::mutex> lock(mtx);
        return q.empty();
    }
};
#include <unordered_map>

class SafeMap {
private:
    std::unordered_map<int, std::string> mp;
    std::mutex mtx;

public:
    void insert(int key, std::string value) {
        std::lock_guard<std::mutex> lock(mtx);
        mp[key] = value;
    }

    std::string get(int key) {
        std::lock_guard<std::mutex> lock(mtx);
        return mp[key];
    }
};

#include <cstdio>

int mainfile() {
    FILE* pipe = _popen("python script.py", "r");
    if (!pipe) return 1;

    char buffer[128];
    while (fgets(buffer, sizeof(buffer), pipe) != nullptr) {
        printf("%s", buffer);
    }

    _pclose(pipe);
    return 0;
}

#include <windows.h>
#include <iostream>

// ---------- CPU USAGE ----------
double getCPUUsage() {
    static FILETIME prevIdle, prevKernel, prevUser;
    FILETIME idle, kernel, user;

    GetSystemTimes(&idle, &kernel, &user);

    ULONGLONG idleDiff = (*(ULONGLONG*)&idle - *(ULONGLONG*)&prevIdle);
    ULONGLONG kernelDiff = (*(ULONGLONG*)&kernel - *(ULONGLONG*)&prevKernel);
    ULONGLONG userDiff = (*(ULONGLONG*)&user - *(ULONGLONG*)&prevUser);

    ULONGLONG total = kernelDiff + userDiff;

    prevIdle = idle;
    prevKernel = kernel;
    prevUser = user;

    if (total == 0) return 0.0;

    return (1.0 - (double)idleDiff / total) * 100.0;
}

// ---------- MEMORY INFO ----------
void printMemory() {
    MEMORYSTATUSEX memInfo;
    memInfo.dwLength = sizeof(memInfo);

    GlobalMemoryStatusEx(&memInfo);

    DWORDLONG totalPhys = memInfo.ullTotalPhys;
    DWORDLONG freePhys = memInfo.ullAvailPhys;

    std::cout << "Total RAM: " << totalPhys / (1024 * 1024) << " MB\n";
    std::cout << "Free RAM : " << freePhys / (1024 * 1024) << " MB\n";
    std::cout << "Used RAM : "
        << (totalPhys - freePhys) / (1024 * 1024) << " MB\n";
}

// ---------- MAIN ----------
int main_cpu() {
    std::cout << "Monitoring CPU & Memory...\n\n";

    while (true) {
        system("cls");

        double cpu = getCPUUsage();
        std::cout << "CPU Usage: " << cpu << " %\n\n";

        printMemory();

        Sleep(1000); // refresh chaque 1 seconde
    }

    return 0;
}

#include <iostream>
#include <thread>
#include <mutex>
#include <memory>
#include <vector>
#include <chrono>

// ================= Logger Singleton =================
class Logger {
private:
    static std::unique_ptr<Logger> instance;
    static std::mutex mtx;

    Logger() {}  // constructeur privé

public:
    // Accès unique au singleton
    static Logger* getInstance() {
        std::lock_guard<std::mutex> lock(mtx);
        if (!instance) {
            instance.reset(new Logger());
        }
        return instance.get();
    }

    void log(const std::string& msg) {
        std::lock_guard<std::mutex> lock(mtx);
        std::cout << "[LOG] " << msg << std::endl;
    }
};

// Initialisation statiques
std::unique_ptr<Logger> Logger::instance = nullptr;
std::mutex Logger::mtx;

// ================= Log Factory =================
class LoggerFactory {
public:
    static Logger* createLogger() {
        return Logger::getInstance();
    }
};

// ================= Exemple fonctions threads =================
void taskJoin(int id) {
    auto logger = LoggerFactory::createLogger();
    logger->log("Thread JOIN #" + std::to_string(id) + " started");
    std::this_thread::sleep_for(std::chrono::seconds(1));
    logger->log("Thread JOIN #" + std::to_string(id) + " finished");
}

void taskDetach(int id) {
    auto logger = LoggerFactory::createLogger();
    logger->log("Thread DETACH #" + std::to_string(id) + " started");
    std::this_thread::sleep_for(std::chrono::seconds(2));
    logger->log("Thread DETACH #" + std::to_string(id) + " finished");
}

// ================= MAIN =================
int mainlog() {
    Logger* logger = LoggerFactory::createLogger();
    logger->log("Main thread started");

    // -------- Thread JOIN --------
    std::thread t1(taskJoin, 1);
    std::thread t2(taskJoin, 2);

    t1.join();  // attend que t1 finisse
    t2.join();  // attend que t2 finisse

    logger->log("JOIN threads finished");

    // -------- Thread DETACH --------
    std::thread t3(taskDetach, 3);
    std::thread t4(taskDetach, 4);

    t3.detach();  // s'exécute en arrière-plan
    t4.detach();  // s'exécute en arrière-plan

    logger->log("DETACH threads running in background");

    // Attend un peu pour voir les logs des threads détachés
    std::this_thread::sleep_for(std::chrono::seconds(3));
    logger->log("Main thread finished");

    return 0;
}


int FindPatterns( char* src, const char* tags)
{

    char* token = strstr(src, tags);
    if (token != NULL) {
        puts(token);
        return (token - src);
    }

}

int main()
{
   const  char* phrase = "hello  world";
   const  char* tag = "world";
   int pos = FindPatterns((char *)phrase, tag);
   std::cout << pos << std::endl;
   mainlog();
}

// Exécuter le programme : Ctrl+F5 ou menu Déboguer > Exécuter sans débogage
// Déboguer le programme : F5 ou menu Déboguer > Démarrer le débogage

// Astuces pour bien démarrer : 
//   1. Utilisez la fenêtre Explorateur de solutions pour ajouter des fichiers et les gérer.
//   2. Utilisez la fenêtre Team Explorer pour vous connecter au contrôle de code source.
//   3. Utilisez la fenêtre Sortie pour voir la sortie de la génération et d'autres messages.
//   4. Utilisez la fenêtre Liste d'erreurs pour voir les erreurs.
//   5. Accédez à Projet > Ajouter un nouvel élément pour créer des fichiers de code, ou à Projet > Ajouter un élément existant pour ajouter des fichiers de code existants au projet.
//   6. Pour rouvrir ce projet plus tard, accédez à Fichier > Ouvrir > Projet et sélectionnez le fichier .sln.
