export module otava.lex;

import std;
import soul.lexer;
import otava.lexer;

template class soul::lexer::Lexer<otava::lexer::OtavaLexer<char32_t>, char32_t>;
