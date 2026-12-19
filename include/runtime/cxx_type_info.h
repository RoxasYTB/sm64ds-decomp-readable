#ifndef TYPEINFO_H
#define TYPEINFO_H

namespace std {
class type_info {
public:
    virtual ~type_info();

protected:
    const char* typeName;
};
}

namespace abi {
class __class_type_info : public std::type_info {
public:
    virtual ~__class_type_info();
};

class __si_class_type_info : public __class_type_info {
public:
    virtual ~__si_class_type_info();

private:
    const __class_type_info* baseType;
};

struct __base_class_type_info {
    const __class_type_info* baseType;
    long offset_flags;
};

class __vmi_class_type_info : public __class_type_info {
public:
    virtual ~__vmi_class_type_info();

private:
    unsigned long flags;
    unsigned long base_count;
    __base_class_type_info base_info[1];
};
}

#endif
