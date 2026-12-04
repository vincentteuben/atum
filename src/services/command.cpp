#include "command.h"
#include "hal/clock.h"
#include "os/os.h"

Command command;

static bool space(char c) { return c==' ' || c=='\t' || c=='\r' || c=='\n'; }
static const char* skip(const char* p) { while (space(*p)) ++p; return p; }
static char upper(char c) { return c>='a' && c<='z' ? char(c-'a'+'A') : c; }
static bool word(const char*& p,const char* token)
{
    const char* q=skip(p);
    while (*token && upper(*q)==*token) { ++q; ++token; }
    if (*token || (*q && !space(*q))) return false;
    p=q;
    return true;
}
static bool number(const char*& p,int n,int& value)
{
    value=0;
    while (n--) {
        if (*p<'0' || *p>'9') return false;
        value=value*10+*p++-'0';
    }
    return true;
}
static bool sep(const char*& p,char c) { if (*p!=c) return false; ++p; return true; }
static bool date(const char*& p,DateTime& d)
{
    p=skip(p);
    return number(p,4,d.year)&&sep(p,'-')&&number(p,2,d.month)&&sep(p,'-')&&number(p,2,d.day);
}
static bool time(const char*& p,DateTime& d)
{
    p=skip(p);
    return number(p,2,d.hour)&&sep(p,':')&&number(p,2,d.minute)&&sep(p,':')&&number(p,2,d.second);
}
static void digits(char*& p,int value,int n)
{
    p+=n;
    for (int i=1;i<=n;++i) { p[-i]=char('0'+value%10); value/=10; }
}
const char* Command::execute_buffer(unsigned length)
{
    if (length>=capacity()) return "ERR TOO_LONG";
    input_[length]=0;
    for (unsigned i=0;i<length;++i) if (!input_[i]) return "ERR BAD_INPUT";
    return exec(input_);
}
const char* Command::exec(const char* line)
{
    if (!line) return "ERR BAD_INPUT";
    const char* p=line;
    if (word(p,"PING") && !*skip(p)) return "PONG";
    p=line;
    if (word(p,"VERSION") && !*skip(p)) return "ATUM 0.0.5";
    p=line;
    if (word(p,"HELP") && !*skip(p)) return "PING VERSION CLOCK GET/SET DATE GET/SET TIME GET/SET APP START";
    p=line;
    if (word(p,"APP")) {
        if (!word(p,"START")) return "ERR BAD_COMMAND";
        return os_start(skip(p)) ? "OK" : "ERR APP_NOT_FOUND";
    }
    p=line;
    bool both=word(p,"CLOCK"), only_date=false, only_time=false;
    if (!both) only_date=word(p,"DATE");
    if (!both && !only_date) only_time=word(p,"TIME");
    if (!both && !only_date && !only_time) return "ERR UNKNOWN_COMMAND";
    if (!clock_device.enabled()) return "ERR CLOCK_DISABLED";
    DateTime d=clock_device.now();
    if (word(p,"GET") && !*skip(p)) {
        char* q=output_;
        if (both || only_date) {
            digits(q,d.year,4); *q++='-'; digits(q,d.month,2); *q++='-'; digits(q,d.day,2);
        }
        if (both) *q++=' ';
        if (both || only_time) {
            digits(q,d.hour,2); *q++=':'; digits(q,d.minute,2); *q++=':'; digits(q,d.second,2);
        }
        *q=0;
        return output_;
    }
    if (!word(p,"SET")) return "ERR BAD_COMMAND";
    if ((both || only_date) && !date(p,d)) return "ERR BAD_DATE";
    if (both && !space(*p)) return "ERR BAD_TIME";
    if ((both || only_time) && !time(p,d)) return "ERR BAD_TIME";
    if (*skip(p) || !clock_device.set(d)) return "ERR BAD_VALUE";
    return "OK";
}
