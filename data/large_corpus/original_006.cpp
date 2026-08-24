#include <iostream>
#include <algorithm>
using namespace std;

void sortFn6(int arr[], int n) {
    for (int i = 0; i < n - 1; i++) {
        for (int j = 0; j < n - i - 1; j++) {
            if (arr[j] > arr[j+1]) swap(arr[j], arr[j+1]);
        }
    }
}

int main() {
    int data[] = {5, 2, 8, 1, 9};
    sortFn6(data, 5);
    return 0;
}
