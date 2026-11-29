#include <iostream>
#include "GengineCommon.h"

int main(int argc, char *argv[])
{
    // generate 64bit integer ID
    std::cout << gng::GengineCommon::generate_random_64bit_id().toHex().toStdString() << std::endl;
    return 0;
}
