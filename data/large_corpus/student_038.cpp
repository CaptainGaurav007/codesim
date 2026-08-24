#include <iostream>
#include <vector>
using namespace std;

int findElement(vector<int> list, int x) {
    for (int j = 0; j < list.size(); j++) {
        if (list[j] == x) {
            return j;
        }
    }
    return -1;
}

int main() {
    vector<int> vec = {1, 3, 5, 7, 9, 11};
    int ans = findElement(vec, 7);
    cout << ans << endl;
    return 0;
}
