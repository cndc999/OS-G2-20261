/* shell.hpp — struct dùng chung + giao diện giữa các module.
 * Luồng: parser -> expander -> executor (-> builtins / jobs). */
#pragma once

#include <optional>
#include <string>
#include <vector>
#include <sys/types.h>

using Args = std::vector<std::string>;

struct Command {
    Args words;                      
    Args argv;                        
    std::optional<std::string> in;    
    std::optional<std::string> out;   
    bool append = false;              
};

struct Pipeline {
    std::vector<Command> cmds;        
    bool background = false;         
    std::string line;                 
};

extern int last_status;               

/* main.cpp */
int run_line(const std::string &line);              

/* parser.cpp */
bool parse_line(const std::string &line, Pipeline &pl);   

/* expander.cpp */
bool expand_pipeline(Pipeline &pl);                

/* executor.cpp */
int execute_pipeline(Pipeline &pl);                

/* jobs.cpp */
int  jobs_add(pid_t pgid, const std::string &cmd);  
void jobs_reap();                                   
void jobs_print();
int  jobs_fg(int id);                               

/* builtins.cpp */
using Builtin = int (*)(const Args &argv);
Builtin builtin_find(const std::string &name);      
