#include <iostream>
#include <cassert>
#include <stdexcept>
#include "chaiscript/chaiscript_defines.hpp"

int main() {
    // Valid inputs should still work
    assert(chaiscript::parse_num<double>("3.14") > 3.13);
    assert(chaiscript::parse_num<double>("3.14") < 3.15);
    assert(chaiscript::parse_num<double>("1e3") > 999);
    assert(chaiscript::parse_num<double>("1.5e2") > 149);
    assert(chaiscript::parse_num<float>("2.5") > 2.4);

    // Invalid input should now throw
    bool threw = false;
    try {
        chaiscript::parse_num<double>("3.14xyz");
    } catch (const std::invalid_argument& e) {
        threw = true;
        std::cout << "Caught expected exception: " << e.what() << std::endl;
    }
    assert(threw && "3.14xyz should have thrown std::invalid_argument");

    // Another invalid input
    threw = false;
    try {
        chaiscript::parse_num<double>("abc");
    } catch (const std::invalid_argument& e) {
        threw = true;
        std::cout << "Caught expected exception: " << e.what() << std::endl;
    }
    assert(threw && "abc should have thrown std::invalid_argument");

    std::cout << "All tests passed!" << std::endl;
    return 0;
}
