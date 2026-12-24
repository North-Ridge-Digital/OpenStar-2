#include "videlicet/control_object.hpp"
#include <iostream>
#include <stdexcept>
using namespace videlicet::runtime::control;

namespace {
void check(bool ok,const char* message) {if(!ok) throw std::runtime_error(message);}
struct Recorder {
    std::vector<std::string> commands,logs;
    ControlObjectEvaluator evaluator() {
        return [this](const ParsedCommand& c)->ControlObjectEvaluation {
            commands.push_back(c.word+"|"+c.rest);
            return {true,"ran:"+c.word,{}};
        };
    }
    std::function<void(const std::string&)> log() {return [this](const std::string& l){logs.push_back(l);};}
};
}

int main() {try {
    {
        // command::parse 100014D0: first word, then the rest after the run of spaces.
        const auto a=parse_command_text("ON   THING  x");
        check(a.word=="ON" && a.rest=="THING  x","rest starts at the first non-space after the word");
        const auto b=parse_command_text("LIST");
        check(b.word=="LIST" && b.rest.empty(),"a word with no rest");
        const auto c=parse_command_text("LIST   ");
        check(c.word=="LIST" && c.rest.empty(),"trailing spaces leave the rest empty");
    }
    {
        // Message 0xBF509A0 only defers; the queue runs at the next `in` (command_in 10015B80),
        // after the incoming command, in order, then it is cleared.
        ControlObjectState state;Recorder r;
        control_object_defer(state,"ON A 1");
        control_object_defer(state,"ON B 2");
        check(state.deferred.size()==2 && r.commands.empty(),"deferral runs nothing");
        control_object_input(state,"ON C 3",r.evaluator(),r.log());
        check(r.commands==std::vector<std::string>{"ON|C 3","ON|A 1","ON|B 2"},"input first, then the deferred commands in order");
        check(state.deferred.empty(),"the deferred queue is cleared");
        control_object_input(state,"ON D 4",r.evaluator(),r.log());
        check(r.commands.size()==4,"a later input does not replay the queue");
        check(state.result=="ran:ON","the result parameter holds the last command's result");
    }
    {
        // FIRST/MORE/LAST chunking: "<PREFIX> <id> <text>", buffered per id; only LAST executes,
        // and FIRST/MORE leave the deferred queue alone.
        ControlObjectState state;Recorder r;
        control_object_defer(state,"WITH kept");
        control_object_input(state,"FIRST job1 ON PA",r.evaluator(),r.log());
        control_object_input(state,"MORE job1 RT-B ",r.evaluator(),r.log());
        check(r.commands.empty() && state.deferred.size()==1,"FIRST and MORE run nothing and keep the queue");
        control_object_input(state,"FIRST job2 ON other",r.evaluator(),r.log());
        control_object_input(state,"LAST job1 END",r.evaluator(),r.log());
        check(r.commands.size()==2 && r.commands[0]=="ON|PART-B END","LAST joins the buffered chunks and runs the command");
        check(r.commands[1]=="WITH|kept","the deferred queue flushes with the assembled command");
        check(state.command_buffers.count("job1")==0 && state.command_buffers.count("job2")==1,"only the finished buffer is erased");
        // A chunk prefix with no id terminator is dropped; LAST without one also skips the queue.
        control_object_defer(state,"WITH again");
        const auto before=r.commands.size();
        control_object_input(state,"LAST noid",r.evaluator(),r.log());
        check(r.commands.size()==before && state.deferred.size()==1,"LAST without a buffer id runs nothing and keeps the queue");
    }
    {
        // set_result 100141A0: results above 0xFA00 split into 64000-byte chunks; the parameter takes
        // the first one, the pending count the rest, and get_next_result_chunk 100122D0 delivers them in order.
        ControlObjectState state;Recorder r;
        const std::string big(150000,'x');
        ControlObjectEvaluator big_eval=[&](const ParsedCommand&){return ControlObjectEvaluation{true,big,{}};};
        control_object_input(state,"LIST",big_eval,r.log());
        check(state.result.size()==64000 && state.pending_result_chunks==2,"first 64000-byte chunk, two pending");
        control_object_next_result_chunk(state);
        check(state.result.size()==64000 && state.pending_result_chunks==1,"second chunk");
        control_object_next_result_chunk(state);
        check(state.result.size()==22000 && state.pending_result_chunks==0,"final short chunk");
        control_object_next_result_chunk(state);
        check(state.result.empty() && state.pending_result_chunks==0,"nothing left gives an empty result");
        // Exactly at the limit is not split.
        ControlObjectEvaluator edge=[&](const ParsedCommand&){return ControlObjectEvaluation{true,std::string(0xFA00,'y'),{}};};
        control_object_input(state,"LIST",edge,r.log());
        check(state.result.size()==0xFA00 && state.pending_result_chunks==0,"0xFA00 bytes stays one chunk");
        // Undelivered chunks are discarded, with the original's warning, by the next result.
        control_object_input(state,"LIST",big_eval,r.log());
        r.logs.clear();
        control_object_input(state,"LIST",edge,r.log());
        check(r.logs.size()==1 && r.logs[0]=="Warning: result chunks discarded! (ControlObject)","discard warning");
        check(state.pending_result_chunks==0,"the discarded chunks no longer pend");
    }
    {
        // Default evaluator: empty entry tables. LIST answers empty; commands through the entries throw;
        // anything else logs and yields an empty result.
        ControlObjectState state;Recorder r;
        auto eval=control_object_default_evaluator(state,r.log());
        control_object_input(state,"LIST",eval,r.log());
        check(state.result.empty() && state.error.empty(),"LIST on empty tables is empty");
        bool threw=false;
        try {control_object_input(state,"ON x y",eval,r.log());} catch(const std::runtime_error&) {threw=true;}
        check(threw,"ON with no entries table is not reconstructed");
        r.logs.clear();
        state.result="stale";
        control_object_input(state,"BOGUS 1",eval,r.log());
        check(r.logs.size()==1 && r.logs[0]=="Unrecognized command: BOGUS","unrecognized command log");
        check(state.result.empty(),"an unrecognized command still writes an empty result");
        state.has_entries=true;
        threw=false;
        try {control_object_input(state,"LIST",control_object_default_evaluator(state,r.log()),r.log());} catch(const std::runtime_error&) {threw=true;}
        check(threw,"LIST with entries is not reconstructed");
    }
    {
        // bound_controls: a ControlDPObject on or below the container registers automatic entries, which LIST
        // would write (redirector_base::list 1000D4E0); the empty listing is only right without them.
        ControlObjectState state;Recorder r;
        state.bound_controls=true;
        bool threw=false;
        try {control_object_input(state,"LIST",control_object_default_evaluator(state,r.log()),r.log());} catch(const std::runtime_error&) {threw=true;}
        check(threw,"LIST with bound controls is not reconstructed");
        state.bound_controls=false;state.remap=true;threw=false;
        try {control_object_input(state,"LIST",control_object_default_evaluator(state,r.log()),r.log());} catch(const std::runtime_error&) {threw=true;}
        check(threw,"LIST with remap is not reconstructed");
    }
    {
        // set_entry_map 100134E0 / parse_line 100096F0: which `entries` / `map` text makes table entries.
        // The editor default is all comment lines: no entries.
        const std::string editor_default="# Format:\n#   key:location:type:min:max:maxchar:description:aux field\n# E.g.:\n"
                                         "#   votes:$top$label*GEOM*TEXT:integer:0:100:8:Prosentage of votes\n"
                                         "#   name:$bottom$name*GEOM*TEXT::::Name of person\n\n";
        check(control_object_entry_count(editor_default)==0,"comment-only text makes no entries");
        check(control_object_entry_count("")==0,"empty text");
        check(control_object_entry_count("a:loc:rest\n")==1,"one entry line");
        check(control_object_entry_count("a:loc:rest\nb:other:\n# c:x:y\n\nd:e:f\n")==3,"entry lines among comments and blanks");
        check(control_object_entry_count("a:loc:rest")==0,"a last line without a newline is never read");
        check(control_object_entry_count("a::rest\n")==0,"an empty location makes no entry");
        check(control_object_entry_count("a:loc\n")==0,"one colon makes no entry");
        check(control_object_entry_count("noseparators\n")==0,"no colon makes no entry");
        check(control_object_entry_count(":loc:\n")==1,"an empty key is still an entry");
        check(control_object_entry_count(" #a:b:c\n")==1,"only a leading '#' marks a comment");
    }
    {
        // find_parent_controlobject 10001290: the ControlAction's own container first, then upward.
        const std::vector<std::optional<std::size_t>> parents{std::nullopt,0,1,2};
        const auto has=[](std::size_t c){return c==1 || c==3;};
        check(find_parent_control_object(parents,2,has)==std::optional<std::size_t>(1),"nearest ancestor");
        check(find_parent_control_object(parents,3,has)==std::optional<std::size_t>(3),"the container itself counts");
        check(!find_parent_control_object(parents,0,has).has_value(),"none above the root");
    }
    std::cout<<"control_object tests passed\n";
    return 0;
} catch(const std::exception& error) {
    std::cerr<<"control_object test failure: "<<error.what()<<"\n";return 1;
}}
