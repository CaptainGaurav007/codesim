#include <iostream>
using namespace std;

// Compute factorial recursively... wait, iteratively
int computeFact(int number) {
    if (number <= 1) {
        return 1;
    }
    int product = 1;
    for (int counter = 2; counter <= number; counter++) {
        product = product * counter;
    }
    return product;
}

int main() {
    int value = 5;
    cout << "Factorial: " << computeFact(value) << endl;
    return 0;
}
