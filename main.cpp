#include "src.hpp"
#include <bits/stdc++.h>
using namespace std;

int main() {
  ios::sync_with_stdio(false);
  cin.tie(nullptr);

  // Input format (deduced): first line regex, second line integer n,
  // followed by n lines of strings to check. Output each as Accepted./Not Accepted.
  string regex;
  if (!(cin >> regex)) return 0;
  int n; if (!(cin >> n)) return 0;
  Grammar::RegexChecker checker(regex);
  for (int i = 0; i < n; ++i) {
    string s; cin >> s;
    cout << s << (checker.Check(s) ? " Accepted." : " Not Accepted.") << '\n';
  }
  return 0;
}

