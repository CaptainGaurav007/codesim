#!/usr/bin/env python3
"""
Generates the 50-file synthetic classroom-scale test corpus referenced in
docs/BENCHMARKS.md, with known ground truth (which files SHOULD match)
so the tool's precision/recall can actually be verified rather than
eyeballed. See BENCHMARKS.md for the results this produced.
"""
import random

random.seed(42)

base_template = '''#include <iostream>
#include <vector>
using namespace std;

int {fn}(vector<int> {arr}, int {target}) {{
    for (int {i} = 0; {i} < {arr}.size(); {i}++) {{
        if ({arr}[{i}] == {target}) {{
            return {i};
        }}
    }}
    return -1;
}}

int main() {{
    vector<int> {data} = {{1, 3, 5, 7, 9, 11}};
    int {result} = {fn}({data}, 7);
    cout << {result} << endl;
    return 0;
}}
'''

varnames_pool = [
    ('linearSearch', 'arr', 'target', 'i', 'data', 'result'),
    ('search', 'nums', 'key', 'idx', 'values', 'pos'),
    ('findElement', 'list', 'x', 'j', 'vec', 'ans'),
    ('locate', 'collection', 'val', 'k', 'items', 'loc'),
]

for i in range(40):
    names = varnames_pool[i % len(varnames_pool)]
    code = base_template.format(fn=names[0], arr=names[1], target=names[2],
                                  i=names[3], data=names[4], result=names[5])
    with open(f'large_corpus/student_{i:03d}.cpp', 'w') as f:
        f.write(code)

different_template = '''#include <iostream>
#include <algorithm>
using namespace std;

void {fn}(int {arr}[], int {n}) {{
    for (int {i} = 0; {i} < {n} - 1; {i}++) {{
        for (int {j} = 0; {j} < {n} - {i} - 1; {j}++) {{
            if ({arr}[{j}] > {arr}[{j}+1]) swap({arr}[{j}], {arr}[{j}+1]);
        }}
    }}
}}

int main() {{
    int {data}[] = {{5, 2, 8, 1, 9}};
    {fn}({data}, 5);
    return 0;
}}
'''
for i in range(10):
    code = different_template.format(fn=f'sortFn{i}', arr='arr', n='n', i='i', j='j', data='data')
    with open(f'large_corpus/original_{i:03d}.cpp', 'w') as f:
        f.write(code)

print('Generated 50 files (40 student_* linear-search variants, 10 original_* bubble-sort variants)')
