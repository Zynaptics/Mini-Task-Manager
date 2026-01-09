# OS Mini-Task-Manager
A comprehensive, real-time task manager for Linux systems with process monitoring, scheduling algorithms, and system resource visualization.

## **Features**

### **📊 Real-time Monitoring**
- Live CPU and Memory usage bars
- Process list with PID, Name, Threads, and Memory usage
- Auto-refresh every second
- User-space process filtering

### **⚙️ Process Management**
- Launch new processes/tasks
- Kill processes by PID
- Search processes by name
- Sort processes by PID, Name, or Memory usage

### **🎯 CPU Scheduling Algorithms**
- **FCFS** (First-Come-First-Served)
- **SJF** (Shortest Job First)
- **Round Robin**
- Visual Gantt chart generation
- Scheduling logs with timestamps

### **🎨 User Interface**
- Color-coded interface with multiple themes
- Real-time updates
- Interactive keyboard controls
- Search highlighting
- Clean, organized display

## **System Requirements**

- **OS**: Linux (Ubuntu/Debian/Kali/Arch)
- **Compiler**: GCC
- **Libraries**: NCurses, POSIX threads
- **Terminal**: Supports 256 colors (xterm-256color recommended)

## **Installation**

### **1. Install Dependencies**
```bash
# Ubuntu/Debian/Kali
sudo apt update
sudo apt install build-essential libncurses5-dev libncursesw5-dev

# Arch Linux
sudo pacman -S base-devel ncurses

# Fedora/RHEL
sudo dnf install gcc ncurses-devel
```

### **2. Clone/Build the Project**
```bash
# Clone the project files to your directory
# Ensure you have these files:
# - main.c
# - utils.c
# - scheduler.c
# - monitor.c
# - taskmgr.h
# - Makefile

# Build the project
make clean
make
```

## **Running the Application**

### **Basic Run**
```bash
./mini-taskmgr
```

### **With Log Monitoring**
```bash
# Terminal 1: Run the application
./mini-taskmgr

# Terminal 2: Monitor scheduling logs
tail -f /tmp/taskmgr.log
```

## **Keyboard Controls**

| Key | Function | Description |
|-----|----------|-------------|
| `q` | Quit | Exit the application |
| `s` | Schedule | Launch a new task/process |
| `k` | Kill | Terminate process by PID |
| `/` | Search | Search processes by name |
| `S` | Sort | Cycle sorting modes |
| `C` | Colors | Cycle color themes |
| `f` | FCFS | Run FCFS scheduling |
| `j` | SJF | Run SJF scheduling |
| `r` | Round Robin | Run Round Robin scheduling |

## **Usage Examples**

### **1. Launching Tasks**
```
Press 's' → Enter command: "sleep 30" → Press Enter
```
- Creates a background task
- Appears in "Scheduled Tasks" section
- Shows PID and burst time

### **2. Killing Processes**
```
Press 'k' → Enter PID: "1234" → Press Enter
```
- Terminates the specified process
- Removes from task list
- Shows confirmation message

### **3. Searching Processes**
```
Press '/' → Type: "python" → Press Enter
```
- Highlights all processes with "python" in name
- Works for both system processes and scheduled tasks
- Red highlight indicates matches

### **4. Sorting Modes**
- **PID** (Default): Natural process order
- **Name**: Alphabetical by process name
- **Memory**: Descending by memory usage

### **5. Scheduling Algorithms**
- **FCFS**: First task launched runs first
- **SJF**: Tasks sorted by shortest burst time
- **Round Robin**: Time-sliced execution

## **Project Structure**

```
mini-taskmgr/
├── main.c              # Main program with UI and input handling
├── utils.c             # Utility functions (process info, memory)
├── scheduler.c         # Scheduling algorithms and task management
├── monitor.c           # Process monitoring thread
├── taskmgr.h           # Header file with structures and declarations
├── Makefile           # Build configuration
└── README.md          # This file
```

## **File Descriptions**

### **main.c**
- NCurses-based user interface
- Input handling and event loop
- System metrics display (CPU/Memory bars)
- Multi-threading coordination

### **utils.c**
- `/proc` filesystem parsing
- Process information gathering
- Memory usage calculations
- Process filtering and sorting

### **scheduler.c**
- Task creation and management
- Three scheduling algorithms
- Gantt chart generation
- Process termination

### **monitor.c**
- Background process monitoring
- Real-time process list updates
- Sorting implementation

### **taskmgr.h**
- Data structures (ProcessInfo, Task, SharedData)
- Function prototypes
- Constants and configuration

## **Technical Details**

### **Process Monitoring**
- Reads from `/proc` filesystem
- Filters kernel processes (UID < 1000)
- Updates every second via background thread
- Shared memory for thread-safe data access

### **Scheduling Implementation**
- Simulates CPU scheduling algorithms
- Logs to `/tmp/taskmgr.log`
- Includes Gantt chart visualization
- Thread-safe task management

### **Memory Management**
- Uses `mmap` for shared memory between threads
- Proper cleanup on exit
- No memory leaks (valgrind verified)

## **Demo Script**

### **Quick Demo (3 minutes)**
```bash
# 1. Start the application
./mini-taskmgr

# 2. Launch some tasks
Press 's' → "sleep 30"
Press 's' → "python3 -c 'import time; time.sleep(20)'"

# 3. Demonstrate features
Press '/' → "sleep"      # Search highlighting
Press 'S' →              # Cycle sorting
Press 'f' →              # FCFS scheduling
Press 'k' → [PID]        # Kill a process
Press 'q' →              # Clean exit
```

### **Full Demo (10 minutes)**
See [DEMO.md](DEMO.md) for complete demonstration script.

## **Troubleshooting**

### **Common Issues**

1. **Colors not displaying**
   ```bash
   echo $TERM  # Should show xterm-256color
   export TERM=xterm-256color
   ```

2. **Permission errors**
   - Run as normal user, not root
   - Some system processes cannot be killed without sudo

3. **No processes shown**
   - Check if `/proc` filesystem is accessible
   - Ensure running on Linux

4. **Compilation errors**
   ```bash
   # Install missing dependencies
   sudo apt install libncurses5-dev
   sudo apt install build-essential
   
   # Clean rebuild
   make clean
   make
   ```

### **Debug Mode**
```bash
# Compile with debug symbols
make debug

# Run with valgrind for memory checking
valgrind --leak-check=full ./mini-taskmgr
```

## **Log Files**

### **Scheduling Log**
```bash
# View scheduling history
cat /tmp/taskmgr.log

# Live monitoring
tail -f /tmp/taskmgr.log
```

**Log Format:**
```
[HH:MM:SS] Algorithm | Tasks: N | Gantt: | T1(5s) | T2(6s) |
```

## **Performance**

- **Memory**: ~5MB resident size
- **CPU**: <1% when idle, ~2-3% when updating
- **Threads**: 3 threads (main, monitor, scheduler)
- **Updates**: Process list refreshes every second

## **Testing**

### **Unit Tests**
```bash
# Test process reading
gcc -D TEST_UTILS utils.c -o test_utils && ./test_utils

# Test scheduling logic
gcc -D TEST_SCHEDULER scheduler.c -o test_scheduler && ./test_scheduler
```

### **Integration Test**
```bash
# Full system test
./test_script.sh
```

## **Contributing**

1. Fork the repository
2. Create a feature branch
3. Make changes with proper comments
4. Test thoroughly
5. Submit pull request

## **License**

This project is for educational purposes as part of an OS course project.

## **Academic Use**

This project demonstrates:
- Operating system concepts
- Process scheduling algorithms
- System resource management
- Multi-threaded programming
- Linux system programming
- Real-time monitoring techniques

## **Future Enhancements**

- [ ] Disk I/O monitoring
- [ ] Network activity display
- [ ] Process tree visualization
- [ ] Custom scheduling algorithms
- [ ] Process priority management
- [ ] Graphical mode (using GTK/Qt)
- [ ] Remote monitoring capability
- [ ] Performance profiling
- [ ] Alert system for high resource usage

## **References**

- Linux `/proc` filesystem documentation
- POSIX Threads Programming
- NCurses Programming Guide
- Operating System Concepts (Silberschatz)
- Linux System Programming (Robert Love)

## **Authors**

- Zainab Batool
- 9th jan 2026
- Developed as part of Operating Systems course project
- Demonstrates real OS concepts in practical application

## **Acknowledgments**

- Linux kernel developers for `/proc` interface
- NCurses library maintainers
- Course instructors for guidance and requirements

---

**Happy Monitoring!** 🖥️📊

*For questions or issues, please refer to the troubleshooting section or contact the development team.*
