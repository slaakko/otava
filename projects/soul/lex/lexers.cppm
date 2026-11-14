export module soul.lex.lexers;

import std;
import soul.lexer;
import soul.lex.slg;
import soul.lex.spg;
import soul.lex.re;

template class soul::lexer::Lexer<soul::lex::slg::SlgLexer<char32_t>, char32_t>;
template class soul::lexer::Lexer<soul::lex::spg::SpgLexer<char32_t>, char32_t>;
template class soul::lexer::Lexer<soul::lex::re::RegExLexer<char32_t>, char32_t>;
