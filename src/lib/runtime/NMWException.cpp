extern "C" void abort(void);

namespace std {
typedef void (*terminate_handler)();

extern terminate_handler thandler;

void dthandler() {
    abort();
}

void terminate() {
    thandler();
}
}
