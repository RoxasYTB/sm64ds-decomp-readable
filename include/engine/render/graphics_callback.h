#ifndef DGRAPH_C_H
#define DGRAPH_C_H

class dGraph_c {
public:
    class callback_c {
    public:
        virtual int GraphCallback0();
        virtual int GraphCallback1();
        virtual int GraphCallback2();
        virtual int GraphCallback3();
    };
};

#endif
