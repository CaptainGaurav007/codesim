#include <iostream>
#include <vector>
using namespace std;

int search(vector<int> nums, int key) {
    for (int idx = 0; idx < nums.size(); idx++) {
        if (nums[idx] == key) {
            return idx;
        }
    }
    return -1;
}

int main() {
    vector<int> values = {1, 3, 5, 7, 9, 11};
    int pos = search(values, 7);
    cout << pos << endl;
    return 0;
}
