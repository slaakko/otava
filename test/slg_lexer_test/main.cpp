import std;
import soul.lexer;
import soul.lex.slg;
import util.file_stream;
import util.path;
import util.system;
import util.unicode;
import util.code_formatter;

int main(int argc, const char** argv)
{
    std::string filePath;
    for (int i = 1; i < argc; ++i)
    {
        std::string arg = argv[i];
        if (i == 1)
        {
            filePath = util::GetFullPath(arg);
        }
    }
    if (filePath.empty())
    {
        std::cerr << "usage: slg_lexer_test FILE" << "\n";
        return 1;
    }
    std::string content = util::ReadFile(filePath);
    std::u32string cnt = util::ToUtf32(content);
    auto lexer = soul::lex::slg::MakeLexer(cnt.c_str(), cnt.c_str() + cnt.length(), filePath);
    util::CodeFormatter formatter(std::cout);
    soul::lexer::TestLexer(lexer, formatter);
    return 0;
}
