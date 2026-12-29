
#ifndef ALU_H
#define ALU_H

class ALU {
private:
    bool zeroFlag;

public:
    ALU();

    int add(int a, int b);
    int subtract(int a, int b);

    int AND(int a, int b);
    int OR(int a, int b);
    int XOR(int a, int b);
    int NOT(int a);

    bool getZeroFlag() const;
};

#endif