#include "math.h"

void Matrix22::reset() {
    pa = 1;
    pb = 0;
    pc = 0;
    pd = 1;
}

void Matrix22::scale(Fixed x, Fixed y) {
    pa = pa / x;
    pb = pb / y;
    pc = pc / x;
    pd = pd / y;
}

void Matrix22::rotate(Fixed angle) {
    Fixed sin_a = angle.sin();
    Fixed cos_a = angle.cos();
    Fixed new_pa = pa * cos_a + pb * sin_a;
    Fixed new_pb = -pa * sin_a + pb * cos_a;
    Fixed new_pc = pc * cos_a + pd * sin_a;
    Fixed new_pd = -pc * sin_a + pd * cos_a;
    pa = new_pa;
    pb = new_pb;
    pc = new_pc;
    pd = new_pd;
}
