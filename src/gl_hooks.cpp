#include "gl_hooks.hpp"

// TODO: Reconstruct and validate the MB Loader GL hook chain.
// Do not install guessed detours: incorrect EGL/GLES hooks can crash the game.
namespace custom_buffers {
bool install_gl_hooks() { return false; }
void remove_gl_hooks() {}
}
