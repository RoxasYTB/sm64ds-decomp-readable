#ifndef DGRAPH_C_H
#define DGRAPH_C_H

class dGraph_c {
public:
    class callback_c {
    public:
        virtual int graph_callback0();
        virtual int graph_callback1();
        virtual int graph_callback2();
        virtual int graph_callback3();
    };
};

#endif
