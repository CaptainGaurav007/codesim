#include <iostream>
#include <vector>
using namespace std;

int locate(vector<int> collection, int val) {
    for (int k = 0; k < collection.size(); k++) {
        if (collection[k] == val) {
            return k;
        }
    }
    return -1;
}

int main() {
    vector<int> items = {1, 3, 5, 7, 9, 11};
    int loc = locate(items, 7);
    cout << loc << endl;
    return 0;
}
