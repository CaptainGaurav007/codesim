#include <iostream>
#include <vector>
using namespace std;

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

double average(vector<double> values) {
    double sum = 0;
    for (double v : values) sum += v;
    return sum / values.size();
}

int main() {
    cout << computeFact(6) << endl;
    vector<double> nums = {1.5, 2.5, 3.5};
    cout << average(nums) << endl;
    return 0;
}
