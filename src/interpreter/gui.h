// gui.h -- the C* graphical interface (cstar --gui).
//
// cstar --gui starts a small web server on this computer only (127.0.0.1) and opens the
// C* page in the web browser: an editor, the console, a debugger (breakpoints, step,
// processes) and a profile view.  The simulator itself runs in a second copy of cstar,
// started with --gui-child, whose standard input and output are pipes to the server:
//
//   browser  <-- HTTP -->  cstar --gui (gui_server.cpp)  <-- pipes -->  cstar --gui-child
//
// The child runs the ordinary command shell (commands.cpp), so every command of the text
// interface works the same.  In addition, whenever the shell waits for the next command it
// writes a state record (gui_child.cpp): JSON between the bytes GUI_REC_BEGIN and
// GUI_REC_END, which the server separates from the program output.  A crash or a fatal
// compilation error ends only the child; the server starts a new one.
#ifndef CSTAR_GUI_H
#define CSTAR_GUI_H
#include <atomic>
namespace Cstar
{
    struct InterpLocal;
    const char GUI_REC_BEGIN = '\x1E';   // record begins; the next byte says what it is
    const char GUI_REC_END = '\x1F';     // record ends
    const char GUI_STOP_BYTE = '\x03';   // sent to the child's input: stop the running program
    extern bool GUIMODE;                    // running as cstar --gui-child
    extern std::atomic<bool> GUISTOP;       // the Stop button was pressed
    extern long GUICMDS;                    // commands read so far (the state record's seq)
    void GUICHILDINIT();                    // set up the child's input (see gui_child.cpp)
    void GUIIDLE();                         // write the state record before reading a command
    void GUIPROFILEROW(InterpLocal *il);    // write one interval of the profile as a record
    void GUIPOLL();                         // called often by EXECUTE: flush the output
    int GUISERVER(int argc, const char *argv[]);   // cstar --gui (gui_server.cpp)
}
#endif
