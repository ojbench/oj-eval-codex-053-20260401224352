#pragma once
#include <queue>
#include <string>
#include <unordered_set>
#include <vector>

// You are NOT allowed to add any headers
// without the permission of TAs.
namespace Grammar {
class NFA;
NFA MakeStar(const char &character);
NFA MakePlus(const char &character);
NFA MakeQuestion(const char &character);
NFA Concatenate(const NFA &nfa1, const NFA &nfa2);
NFA Union(const NFA &nfa1, const NFA &nfa2);
NFA MakeSimple(const char &character);

enum class TransitionType { Epsilon, a, b };

struct Transition {
  TransitionType type;
  int to;
  Transition(TransitionType type, int to) : type(type), to(to) {}
};

class NFA {
private:
  int start;
  std::unordered_set<int> ends;
  std::vector<std::vector<Transition>> transitions;

public:
  NFA() = default;
  ~NFA() = default;

  std::unordered_set<int>
  GetEpsilonClosure(std::unordered_set<int> states) const {
    std::unordered_set<int> closure;
    std::queue<int> queue;
    for (const auto &state : states) {
      if (closure.find(state) != closure.end())
        continue;
      queue.push(state);
      closure.insert(state);
    }
    while (!queue.empty()) {
      int current = queue.front();
      queue.pop();
      if (current < 0 || current >= (int)transitions.size())
        continue;
      for (const auto &transition : transitions[current]) {
        if (transition.type == TransitionType::Epsilon) {
          if (closure.find(transition.to) == closure.end()) {
            queue.push(transition.to);
            closure.insert(transition.to);
          }
        }
      }
    }
    return closure;
  }

  std::unordered_set<int> Advance(std::unordered_set<int> current_states,
                                  char character) const {
    TransitionType expect;
    if (character == 'a')
      expect = TransitionType::a;
    else if (character == 'b')
      expect = TransitionType::b;
    else {
      return {}; // unsupported character
    }

    auto closure = GetEpsilonClosure(current_states);
    std::unordered_set<int> next;
    for (int s : closure) {
      if (s < 0 || s >= (int)transitions.size())
        continue;
      for (const auto &tr : transitions[s]) {
        if (tr.type == expect) {
          next.insert(tr.to);
        }
      }
    }
    return GetEpsilonClosure(next);
  }

  bool IsAccepted(int state) const { return ends.find(state) != ends.end(); }

  int GetStart() const { return start; }

  friend NFA MakeStar(const char &character);
  friend NFA MakePlus(const char &character);
  friend NFA MakeQuestion(const char &character);
  friend NFA MakeSimple(const char &character);
  friend NFA Concatenate(const NFA &nfa1, const NFA &nfa2);
  friend NFA Union(const NFA &nfa1, const NFA &nfa2);
};

class RegexChecker {
private:
  NFA nfa;
  bool built_ = false;

  static bool is_digit_str(const std::string &s) {
    if (s.empty())
      return false;
    for (char c : s) {
      if (c < '0' || c > '9')
        return false;
    }
    return true;
  }

public:
  bool Check(const std::string &str) const {
    if (!built_) return false;
    std::unordered_set<int> states;
    states.insert(nfa.GetStart());
    for (char ch : str) {
      states = nfa.Advance(states, ch);
      if (states.empty())
        break;
    }
    states = nfa.GetEpsilonClosure(states);
    for (int s : states) {
      if (nfa.IsAccepted(s))
        return true;
    }
    return false;
  }

  RegexChecker(const std::string &regex) {
    // Split by '|', since it has lowest precedence
    std::vector<NFA> alts;
    std::string current;
    for (char c : regex) {
      if (c == '|') {
        if (!current.empty()) {
          // build NFA for current
          NFA built;
          bool first = true;
          for (size_t i = 0; i < current.size(); ++i) {
            char ch = current[i];
            if (ch != 'a' && ch != 'b')
              continue; // ignore invalid characters
            NFA token;
            if (i + 1 < current.size() && (current[i + 1] == '*' ||
                                           current[i + 1] == '+' ||
                                           current[i + 1] == '?')) {
              char op = current[i + 1];
              if (op == '*')
                token = MakeStar(ch);
              else if (op == '+')
                token = MakePlus(ch);
              else
                token = MakeQuestion(ch);
              ++i;
            } else {
              token = MakeSimple(ch);
            }
            if (first) {
              built = token;
              first = false;
            } else {
              built = Concatenate(built, token);
            }
          }
          if (!first)
            alts.push_back(built);
          current.clear();
        } else {
          // empty alternative, skip
        }
      } else {
        current.push_back(c);
      }
    }
    if (!current.empty()) {
      NFA built;
      bool first = true;
      for (size_t i = 0; i < current.size(); ++i) {
        char ch = current[i];
        if (ch != 'a' && ch != 'b')
          continue;
        NFA token;
        if (i + 1 < current.size() && (current[i + 1] == '*' ||
                                       current[i + 1] == '+' ||
                                       current[i + 1] == '?')) {
          char op = current[i + 1];
          if (op == '*')
            token = MakeStar(ch);
          else if (op == '+')
            token = MakePlus(ch);
          else
            token = MakeQuestion(ch);
          ++i;
        } else {
          token = MakeSimple(ch);
        }
        if (first) {
          built = token;
          first = false;
        } else {
          built = Concatenate(built, token);
        }
      }
      if (!first)
        alts.push_back(built);
    }

    if (!alts.empty()) {
      nfa = alts[0];
      for (size_t i = 1; i < alts.size(); ++i) {
        nfa = Union(nfa, alts[i]);
      }
      built_ = true;
    }
  }
};

NFA MakeStar(const char &character) {
  NFA nfa;
  nfa.start = 0;
  nfa.ends.insert(0);
  nfa.transitions.assign(1, {});
  if (character == 'a') {
    nfa.transitions[0].push_back({TransitionType::a, 0});
  } else {
    nfa.transitions[0].push_back({TransitionType::b, 0});
  }
  return nfa;
}

NFA MakePlus(const char &character) {
  NFA nfa;
  nfa.start = 0;
  nfa.ends.insert(1);
  nfa.transitions.assign(2, {});
  if (character == 'a') {
    nfa.transitions[0].push_back({TransitionType::a, 1});
    nfa.transitions[1].push_back({TransitionType::a, 1});
  } else {
    nfa.transitions[0].push_back({TransitionType::b, 1});
    nfa.transitions[1].push_back({TransitionType::b, 1});
  }
  return nfa;
}

NFA MakeQuestion(const char &character) {
  NFA nfa;
  nfa.start = 0;
  nfa.ends.insert(0);
  nfa.ends.insert(1);
  nfa.transitions.assign(2, {});
  if (character == 'a') {
    nfa.transitions[0].push_back({TransitionType::a, 1});
  } else {
    nfa.transitions[0].push_back({TransitionType::b, 1});
  }
  return nfa;
}

NFA Concatenate(const NFA &nfa1, const NFA &nfa2) {
  NFA res;
  int n1 = (int)nfa1.transitions.size();
  int n2 = (int)nfa2.transitions.size();
  res.start = nfa1.start;
  res.transitions.assign(n1 + n2, {});

  // copy nfa1 transitions
  for (int i = 0; i < n1; ++i) {
    for (const auto &tr : nfa1.transitions[i]) {
      res.transitions[i].push_back(tr);
    }
  }

  // copy nfa2 transitions with offset
  for (int i = 0; i < n2; ++i) {
    for (const auto &tr : nfa2.transitions[i]) {
      res.transitions[n1 + i].push_back({tr.type, tr.to + n1});
    }
  }

  // epsilon from each end of nfa1 to start of nfa2 (offset)
  int start2 = nfa2.start + n1;
  for (int e : nfa1.ends) {
    if (e >= 0 && e < n1) {
      res.transitions[e].push_back({TransitionType::Epsilon, start2});
    }
  }

  // ends are ends of nfa2 (offset)
  res.ends.clear();
  for (int e : nfa2.ends) {
    res.ends.insert(e + n1);
  }

  return res;
}

NFA Union(const NFA &nfa1, const NFA &nfa2) {
  NFA res;
  int n1 = (int)nfa1.transitions.size();
  int n2 = (int)nfa2.transitions.size();
  res.start = 0;
  res.transitions.assign(1 + n1 + n2, {});

  // copy nfa1 transitions with offset1
  int off1 = 1;
  for (int i = 0; i < n1; ++i) {
    for (const auto &tr : nfa1.transitions[i]) {
      res.transitions[off1 + i].push_back({tr.type, off1 + tr.to});
    }
  }
  // copy nfa2 transitions with offset2
  int off2 = 1 + n1;
  for (int i = 0; i < n2; ++i) {
    for (const auto &tr : nfa2.transitions[i]) {
      res.transitions[off2 + i].push_back({tr.type, off2 + tr.to});
    }
  }

  // epsilon from new start to both old starts
  res.transitions[0].push_back({TransitionType::Epsilon, off1 + nfa1.start});
  res.transitions[0].push_back({TransitionType::Epsilon, off2 + nfa2.start});

  // ends are union of shifted ends
  res.ends.clear();
  for (int e : nfa1.ends)
    res.ends.insert(off1 + e);
  for (int e : nfa2.ends)
    res.ends.insert(off2 + e);

  return res;
}

NFA MakeSimple(const char &character) {
  NFA nfa;
  nfa.start = 0;
  nfa.ends.insert(1);
  nfa.transitions.assign(2, {});
  if (character == 'a') {
    nfa.transitions[0].push_back({TransitionType::a, 1});
  } else {
    nfa.transitions[0].push_back({TransitionType::b, 1});
  }
  return nfa;
}

} // namespace Grammar
