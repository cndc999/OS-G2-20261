/* parser.cpp — tách dòng lệnh thành Pipeline: từ, |, <, >, >>, &.
 * Không expand gì cả; chỉ cần nhận biết ngoặc để không tách nhầm "hello world". */
#include <cctype>
#include <iostream>
#include "shell.hpp"


static char at(const std::string &s, size_t k) { return k < s.size() ? s[k] : '\0'; }

static bool is_op(char c) { return c == '|' || c == '<' || c == '>' || c == '&'; }

static bool is_space(char c) { return std::isspace(static_cast<unsigned char>(c)); }


static bool read_word(const std::string &s, size_t &i, std::string &word)
{
    size_t start = i;
    while (at(s, i) && !is_space(s[i]) && !is_op(s[i])) {
        char c = s[i];
        if (c == '\\') {
            i++;
            if (at(s, i)) i++;
        } else if (c == '\'' || c == '"' || c == '`') {
            char q = s[i++];
            while (at(s, i) && s[i] != q) {
                if (q != '\'' && s[i] == '\\' && at(s, i + 1)) {
                    i++;  
                } else if (q == '"' && s[i] == '`') {
                
                    for (i++; at(s, i) && s[i] != '`'; i++)
                        if (s[i] == '\\' && at(s, i + 1)) i++;
                    if (!at(s, i)) {
                        q = '`';
                        break;
                    }
                }
                i++;
            }
            if (!at(s, i)) {
                std::cerr << "myshell: thiếu dấu đóng " << q << "\n";
                return false;
            }
            i++;
        } else {
            i++;
        }
    }
    word = s.substr(start, i - start);
    return true;
}

bool parse_line(const std::string &line, Pipeline &pl)
{
    pl = Pipeline{};
    pl.line = line;
    pl.cmds.emplace_back();
    auto syntax = [] {
        std::cerr << "myshell: lỗi cú pháp\n";
        return false;
    };

    size_t i = 0;
    for (;;) {
        while (is_space(at(line, i))) i++;
        if (!at(line, i) || line[i] == '#') break;  
        if (pl.background) return syntax();         

        Command &c = pl.cmds.back();
        char ch = line[i];
        if (ch == '|') {
            if (c.words.empty()) return syntax();
            pl.cmds.emplace_back();                 
            i++;
        } else if (ch == '&') {
            pl.background = true;
            i++;
        } else if (ch == '<' || ch == '>') {
            bool in = ch == '<', app = ch == '>' && at(line, i + 1) == '>';
            i += app ? 2 : 1;
            while (is_space(at(line, i))) i++;
            if (!at(line, i) || is_op(line[i])) return syntax();
            std::string w;
            if (!read_word(line, i, w)) return false;
            (in ? c.in : c.out) = w;                
            if (!in) c.append = app;
        } else {
            std::string w;
            if (!read_word(line, i, w)) return false;
            char next = at(line, i);
            if ((next == '<' || next == '>') && w.find_first_not_of("0123456789") == std::string::npos) {
                
                std::cerr << "myshell: chưa hỗ trợ redirect theo số fd (" << w << next << ")\n";
                return false;
            }
            c.words.push_back(w);
        }
    }

    const Command &last = pl.cmds.back();
    if (last.words.empty()) {
        if (pl.cmds.size() > 1 || pl.background || last.in || last.out) return syntax();
        pl.cmds.clear();                           
    }
    return true;
}
