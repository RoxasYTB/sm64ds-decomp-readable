extern "C" void abort(void);

namespace std {
typedef void (*terminate_handler)();

extern terminate_handler s_terminate_handler;

void default_terminate_handler()
{
    abort();
}

void terminate()
{
    s_terminate_handler();
}
}
