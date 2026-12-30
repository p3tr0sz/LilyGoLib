/**
 * @file  web_files_host_server.h
 * @brief Takes the place of the web server for web_files_host_test.cpp: a request goes straight to a tool of the watch.
 */
#pragma once

#include "../core/memory/tests/temporary_folder.h"
#include "../web_tools.h"

#include <string>

extern std::string s_card;                  /* its folder; "" when none is in */
extern std::string s_query;                 /* the value of the only parameter of a GET */
extern int s_times_given_back;              /* the lock during the last request, so that another thread could have it */
extern bool s_ui_had_to_wait;               /* while something was sent */

/* The status of the answer. */
int ask(const web_tool_t &tool, const char *method, const char *path, const std::string &body = "{}");
bool answer_has(const char *text);

struct Card {
    Card() : accounts(folder.file("card/totp/accounts.tsv")), accounts_folder(folder.file("card/totp")),
             csv(folder.file("card/a.csv")), rule(folder.file("card/automation/a.json")),
             other_rule(folder.file("card/automation/b.json")), rules(folder.file("card/automation")),
             script(folder.file("card/scripts/a.scr")), scripts(folder.file("card/scripts")), root(folder.file("card"))
    {
        mkdir(root.c_str(), 0775);
        s_card = root;
    }
    ~Card() { s_card.clear(); s_query.clear(); }

    TemporaryFolder folder;
    const std::string accounts, accounts_folder, csv, rule, other_rule, rules, script, scripts, root;
};
