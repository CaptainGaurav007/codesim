#include <iostream>
#include <vector>
using namespace std;

int linearSearch(vector<int> arr, int target) {
    for (int i = 0; i < arr.size(); i++) {
        if (arr[i] == target) {
            return i;
        }
    }
    return -1;
}

int main() {
    vector<int> data = {1, 3, 5, 7, 9, 11};
    int result = linearSearch(data, 7);
    cout << result << endl;
    return 0;
}
