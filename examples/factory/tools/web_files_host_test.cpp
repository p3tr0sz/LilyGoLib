#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  web_files_host_test.cpp
 * @brief Host tests of the accounts, Wardrive, rules and scripts: what a bad or full card costs, what the browser is told,
 *        and that a slow browser stops nobody. (tools/run_web_files_host_test.sh)
 */
#include "host_test.h"
#include "web_files_host_server.h"

#include "../services/locked_files/tests/full_card.h"

bool totp_list(std::vector<std::string> &labels, std::vector<std::string> &codes, std::vector<int> &remaining);
bool totp_delete_index(int id, const std::string &label);

namespace {

const char *const AN_ACCOUNT = "{\"issuer\":\"Mail\",\"account\":\"me\",\"secret\":\"JBSWY3DPEHPK3PXP\"}";
const char *const EXPORT = "{\"path\":\"/sd/a.csv\"}";

}   // namespace

/* ---------------------------------------------------------------- the accounts */

TEST(accounts_begin_with_none_and_are_kept)
{
    const Card card;
    EXPECT_EQ(ask(web_tool_totp, "GET", "/api/totp"), 200);
    EXPECT_TRUE(answer_has("\"accounts\":[]"));
    EXPECT_EQ(s_times_given_back, 1);           /* "none yet" is about the card that was read */
    for (int i = 0; i < 3; i++) EXPECT_EQ(ask(web_tool_totp, "POST", "/api/totp/add", AN_ACCOUNT), 200);
    EXPECT_TRUE(answer_has("\"id\":2"));
    EXPECT_EQ(s_times_given_back, 1);           /* no other card and no other change between the load and the save */
    EXPECT_EQ(ask(web_tool_totp, "POST", "/api/totp/delete", "{\"id\":1}"), 200);
    EXPECT_EQ(ask(web_tool_totp, "POST", "/api/totp/delete", "{\"id\":2}"), 404);
    EXPECT_TRUE(contents_of(card.accounts) == "Mail\tme\tJBSWY3DPEHPK3PXP\t6\t30\nMail\tme\tJBSWY3DPEHPK3PXP\t6\t30\n");
}

TEST(accounts_that_cannot_be_read_are_not_replaced)
{
    const Card card;
    std::vector<std::string> labels, codes;
    std::vector<int> remaining;
    EXPECT_EQ(ask(web_tool_totp, "POST", "/api/totp/add", AN_ACCOUNT), 200);
    const std::string before = contents_of(card.accounts);
    chmod(card.accounts.c_str(), 0);
    EXPECT_EQ(ask(web_tool_totp, "POST", "/api/totp/add", AN_ACCOUNT), 500);
    EXPECT_TRUE(answer_has("read_failed"));
    EXPECT_EQ(ask(web_tool_totp, "POST", "/api/totp/delete", "{\"id\":0}"), 500);
    EXPECT_TRUE(answer_has("read_failed"));
    EXPECT_EQ(ask(web_tool_totp, "GET", "/api/totp"), 500);
    EXPECT_FALSE(totp_delete_index(0, "Mail - me"));
    EXPECT_FALSE(totp_list(labels, codes, remaining));
    chmod(card.accounts.c_str(), 0600);
    EXPECT_TRUE(contents_of(card.accounts) == before);
    EXPECT_TRUE(totp_list(labels, codes, remaining));
    EXPECT_EQ(labels.size(), 1u);
}

TEST(accounts_tell_a_full_card_from_none)
{
    {
        const Card card;
        EXPECT_EQ(ask(web_tool_totp, "POST", "/api/totp/add", AN_ACCOUNT), 200);
        const std::string before = contents_of(card.accounts);
        {
            const FullCard full(40);
            EXPECT_EQ(ask(web_tool_totp, "POST", "/api/totp/add", AN_ACCOUNT), 500);
            EXPECT_TRUE(answer_has("write_failed"));
        }
        EXPECT_TRUE(contents_of(card.accounts) == before);
    }
    EXPECT_EQ(ask(web_tool_totp, "POST", "/api/totp/add", AN_ACCOUNT), 503);
    EXPECT_TRUE(answer_has("sd_missing"));
    EXPECT_EQ(ask(web_tool_totp, "POST", "/api/totp/delete", "{\"id\":0}"), 503);
    EXPECT_EQ(ask(web_tool_totp, "GET", "/api/totp"), 200);
}

/* The browser or the watch shows a list from before a change. */
TEST(accounts_are_deleted_by_place_and_name)
{
    const Card card;
    const std::string bank = "Bank\tme\tJBSWY3DPEHPK3PXP\t6\t30\n", mail = "Mail\tme\tJBSWY3DPEHPK3PXP\t6\t30\n";
    mkdir(card.accounts_folder.c_str(), 0775);
    put_file(card.accounts, bank + mail + bank);
    for (const char *wrong : { "{\"id\":0,\"issuer\":\"Mail\",\"account\":\"me\"}", "{\"id\":0,\"issuer\":\"Mail\"}", "{\"id\":0,\"account\":\"you\"}" }) {
        EXPECT_EQ(ask(web_tool_totp, "POST", "/api/totp/delete", wrong), 409);
    }
    EXPECT_FALSE(totp_delete_index(0, "Mail - me"));
    EXPECT_TRUE(contents_of(card.accounts) == bank + mail + bank);
    EXPECT_EQ(ask(web_tool_totp, "POST", "/api/totp/delete", "{\"id\":0,\"issuer\":\"Bank\",\"account\":\"me\"}"), 200);
    EXPECT_TRUE(contents_of(card.accounts) == mail + bank);
    EXPECT_TRUE(totp_delete_index(0, "Mail - me"));
    EXPECT_TRUE(contents_of(card.accounts) == bank);
    EXPECT_EQ(ask(web_tool_totp, "POST", "/api/totp/delete", "{\"id\":0}"), 200);      /* an older page */
}

/* A line end or a tab in it would end the line of the file. */
TEST(accounts_take_a_secret_pasted_with_its_line_end)
{
    const Card card;
    EXPECT_EQ(ask(web_tool_totp, "POST", "/api/totp/add", "{\"issuer\":\"Mail\",\"secret\":\"jbsw y3dp\\tehpk3pxp\\n\"}"), 200);
    EXPECT_TRUE(contents_of(card.accounts) == "Mail\t\tJBSWY3DPEHPK3PXP\t6\t30\n");
}

/* The watch stopped between the removal of the old file and the renaming of the new one. */
TEST(accounts_survive_a_full_card_after_a_stop)
{
    const Card card;
    for (int i = 0; i < 3; i++) EXPECT_EQ(ask(web_tool_totp, "POST", "/api/totp/add", AN_ACCOUNT), 200);
    const std::string before = contents_of(card.accounts);
    rename(card.accounts.c_str(), (card.accounts + ".tmp").c_str());
    {
        const FullCard full(40);
        EXPECT_EQ(ask(web_tool_totp, "POST", "/api/totp/add", AN_ACCOUNT), 500);
    }
    EXPECT_EQ(ask(web_tool_totp, "GET", "/api/totp"), 200);
    EXPECT_TRUE(answer_has("\"id\":2"));
    EXPECT_TRUE(contents_of(card.accounts) == before);
}

/* A save would lose what the app did not take from it. */
TEST(accounts_of_somebody_else_are_shown_and_not_changed)
{
    const Card card;
    const std::string bank = "Bank\tme\tJBSWY3DPEHPK3PXP\t6\t30\n";
    std::string many;
    for (int i = 0; i < 51; i++) many += bank;
    mkdir(card.accounts_folder.c_str(), 0775);
    for (const std::string &file : { many, bank + "Mail\tme\tJBSWY3DPEHPK3PXP\n", bank + "Mail\tme\tJBSWY3DPEHPK3PXP\t6\t30\tnote\n" }) {
        put_file(card.accounts, file);
        EXPECT_EQ(ask(web_tool_totp, "GET", "/api/totp"), 200);
        EXPECT_TRUE(answer_has("\"issuer\":\"Bank\""));
        EXPECT_EQ(ask(web_tool_totp, "POST", "/api/totp/add", AN_ACCOUNT), 409);
        EXPECT_EQ(ask(web_tool_totp, "POST", "/api/totp/delete", "{\"id\":0}"), 409);
        EXPECT_FALSE(totp_delete_index(0, "Bank - me"));
        EXPECT_TRUE(contents_of(card.accounts) == file);
    }
    put_file(card.accounts, bank + std::string(64 * 1024, '\n'));
    EXPECT_EQ(ask(web_tool_totp, "POST", "/api/totp/add", AN_ACCOUNT), 500);
    put_file(card.accounts, "\r\n\nBank\tme\tJBSWY3DPEHPK3PXP\t6\t30\r\n\n");      /* empty lines and those of Windows are no fault */
    EXPECT_EQ(ask(web_tool_totp, "POST", "/api/totp/delete", "{\"id\":0}"), 200);
    EXPECT_TRUE(contents_of(card.accounts).empty());
}

/* ---------------------------------------------------------------- Wardrive */

TEST(wardrive_sends_nothing_with_its_mutex_held)
{
    const Card card;
    s_ui_had_to_wait = false;
    EXPECT_EQ(ask(web_tool_wardrive, "POST", "/api/wardrive/scan"), 409);
    EXPECT_EQ(ask(web_tool_wardrive, "POST", "/api/wardrive/start"), 200);
    EXPECT_TRUE(answer_has("\"running\":true"));
    EXPECT_EQ(ask(web_tool_wardrive, "POST", "/api/wardrive/scan"), 202);
    EXPECT_EQ(ask(web_tool_wardrive, "GET", "/api/wardrive"), 200);
    EXPECT_TRUE(answer_has("\"ssid\":\"Home\"") && answer_has("\"scanning\":false"));
    EXPECT_EQ(ask(web_tool_wardrive, "POST", "/api/wardrive/export", EXPORT), 200);
    EXPECT_EQ(ask(web_tool_wardrive, "POST", "/api/wardrive/stop"), 200);
    EXPECT_TRUE(answer_has("\"running\":false") && answer_has("\"count\":1"));
    EXPECT_EQ(ask(web_tool_wardrive, "POST", "/api/wardrive/clear"), 200);
    EXPECT_TRUE(answer_has("\"count\":0"));
    EXPECT_FALSE(s_ui_had_to_wait);
}

TEST(wardrive_tells_a_full_card_from_none_and_keeps_the_last_export)
{
    {
        const Card card;
        EXPECT_EQ(ask(web_tool_wardrive, "POST", "/api/wardrive/start"), 200);
        EXPECT_EQ(ask(web_tool_wardrive, "POST", "/api/wardrive/scan"), 202);
        EXPECT_EQ(ask(web_tool_wardrive, "POST", "/api/wardrive/export", EXPORT), 200);
        EXPECT_TRUE(answer_has("\"rows\":1,\"skipped\":0"));
        const std::string before = contents_of(card.csv);
        EXPECT_TRUE(before.find("00:11:22:33:44:55,Home") != std::string::npos);
        {
            const FullCard full(40);
            EXPECT_EQ(ask(web_tool_wardrive, "POST", "/api/wardrive/export", EXPORT), 500);
            EXPECT_TRUE(answer_has("write_failed"));
        }
        EXPECT_TRUE(contents_of(card.csv) == before);
        EXPECT_TRUE(contents_of(card.csv + ".tmp").empty());
    }
    EXPECT_EQ(ask(web_tool_wardrive, "POST", "/api/wardrive/export", EXPORT), 503);
    EXPECT_TRUE(answer_has("sd_missing"));
    EXPECT_EQ(ask(web_tool_wardrive, "POST", "/api/wardrive/export", "{\"path\":\"/etc/a.csv\"}"), 400);
    const Card card;
    mkdir(card.csv.c_str(), 0775);
    EXPECT_EQ(ask(web_tool_wardrive, "POST", "/api/wardrive/export", EXPORT), 500);     /* the name of an empty folder */
    wardrive_stop();
}

/* ---------------------------------------------------------------- rules and scripts */

TEST(a_rule_that_cannot_be_read_is_not_replaced)
{
    const Card card;
    const std::string rule = "{\"id\":\"a\",\"on\":\"nfc.tag\",\"note\":\"" + std::string(9000, 'x') + "\"}";
    EXPECT_EQ(ask(web_tool_automation, "POST", "/api/automation/save", "{\"id\":\"a\",\"on\":\"nfc.tag\"}"), 200);
    EXPECT_TRUE(automation_set_enabled("a", false));
    const std::string before = contents_of(card.rule);
    EXPECT_TRUE(before == "{\"id\":\"a\",\"on\":\"nfc.tag\",\"enabled\":false}");
    s_query = "a";
    chmod(card.rule.c_str(), 0);
    EXPECT_FALSE(automation_set_enabled("a", true));
    EXPECT_EQ(ask(web_tool_automation, "GET", "/api/automation/read"), 500);
    EXPECT_EQ(ask(web_tool_automation, "GET", "/api/automation/list"), 200);
    EXPECT_TRUE(answer_has("\"rules\":[]"));
    chmod(card.rule.c_str(), 0600);
    EXPECT_TRUE(contents_of(card.rule) == before);
    EXPECT_EQ(ask(web_tool_automation, "GET", "/api/automation/read"), 200);

    EXPECT_EQ(ask(web_tool_automation, "POST", "/api/automation/save", "{\"id\":\"b\",\"on\":\"x\"}"), 200);
    chmod(card.rule.c_str(), 0);
    EXPECT_EQ(ask(web_tool_automation, "GET", "/api/automation/list"), 200);
    EXPECT_TRUE(answer_has("\"rules\":[{\"id\":\"b\""));
    chmod(card.rule.c_str(), 0600);

    for (const std::string &other : { rule, std::string("[1]") }) {     /* too long, or no rule at all: by another program */
        put_file(card.rule, other);
        EXPECT_FALSE(automation_set_enabled("a", false));
        EXPECT_TRUE(contents_of(card.rule) == other);
    }
    EXPECT_TRUE(automation_delete_rule("a"));
    EXPECT_EQ(ask(web_tool_automation, "GET", "/api/automation/read"), 404);
}

TEST(a_part_of_a_script_is_not_given_to_the_editor)
{
    const Card card;
    s_query = "a.scr";
    EXPECT_EQ(ask(web_tool_script, "GET", "/api/script/read"), 404);
    EXPECT_EQ(ask(web_tool_script, "POST", "/api/script/save", "{\"name\":\"a.scr\",\"source\":\"echo 1\"}"), 200);
    EXPECT_EQ(ask(web_tool_script, "GET", "/api/script/read"), 200);
    EXPECT_TRUE(answer_has("echo 1"));
    EXPECT_EQ(ask(web_tool_script, "GET", "/api/script/list"), 200);
    EXPECT_TRUE(answer_has("\"scripts\":[{\"name\":\"a.scr\",\"size\":6}]"));
    {
        const FullCard full(40);
        const std::string longer = "{\"name\":\"a.scr\",\"source\":\"" + std::string(100, 'x') + "\"}";
        EXPECT_EQ(ask(web_tool_script, "POST", "/api/script/save", longer), 500);
    }
    EXPECT_TRUE(contents_of(card.script) == "echo 1");
    chmod(card.script.c_str(), 0);
    EXPECT_EQ(ask(web_tool_script, "GET", "/api/script/read"), 500);
    chmod(card.script.c_str(), 0600);
    std::string source;
    put_file(card.script, std::string(16384, 'x'));
    EXPECT_TRUE(script_read_file("a.scr", source) && source.size() == 16384);
    EXPECT_EQ(ask(web_tool_script, "GET", "/api/script/read"), 200);
    put_file(card.script, std::string(16385, 'x'));
    EXPECT_FALSE(script_read_file("a.scr", source));
    EXPECT_EQ(ask(web_tool_script, "GET", "/api/script/read"), 500);
    EXPECT_EQ(ask(web_tool_script, "POST", "/api/script/delete", "{\"name\":\"a.scr\"}"), 200);
}

#endif
