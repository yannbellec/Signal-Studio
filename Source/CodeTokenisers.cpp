#include "CodeTokenisers.h"
#include <cstring>

namespace
{
using TT = juce::CPlusPlusCodeTokeniser;

static bool isPythonKeyword (juce::String::CharPointerType token, int tokenLength) noexcept
{
    static const char* const k2[] = { "if", "in", "is", "or", nullptr };
    static const char* const k3[] = { "def", "for", "try", "del", "and", "not", "as", nullptr };
    static const char* const k4[] = { "else", "elif", "from", "pass", "with", "True", "None", "case", nullptr };
    static const char* const k5[] = { "class", "while", "break", "yield", "raise", "False", "async", "await", "match", nullptr };
    static const char* const k6[] = { "import", "return", "lambda", "assert", "global", nullptr };
    static const char* const k7[] = { "finally", "nonlocal", "except", "continue", nullptr };

    const char* const* table = nullptr;
    switch (tokenLength)
    {
        case 2: table = k2; break;
        case 3: table = k3; break;
        case 4: table = k4; break;
        case 5: table = k5; break;
        case 6: table = k6; break;
        case 7: table = k7; break;
        default: return false;
    }
    if (table == nullptr)
        return false;
    for (int i = 0; table[i] != nullptr; ++i)
        if (token.compare (juce::CharPointer_ASCII (table[i])) == 0)
            return true;
    return false;
}

/** Après avoir consommé les trois quotes d’ouverture, avance jusqu’à la séquence de fermeture. */
template <typename Iterator>
static void skipUntilTripleQuoteClose (Iterator& source, juce::juce_wchar q) noexcept
{
    int run = 0;
    for (;;)
    {
        const auto c = source.nextChar();
        if (c == 0)
            break;
        if (c == q)
        {
            if (++run >= 3)
                break;
        }
        else
        {
            run = 0;
        }
    }
}

template <typename Iterator>
static int parsePythonIdentifier (Iterator& source) noexcept
{
    int tokenLength = 0;
    juce::String::CharPointerType::CharType buf[96] = {};
    juce::String::CharPointerType possible (buf);

    while (juce::CppTokeniserFunctions::isIdentifierBody (source.peekNextChar()))
    {
        auto c = source.nextChar();
        if (tokenLength < 95)
            possible.write (c);
        ++tokenLength;
    }
    if (tokenLength > 0)
        possible.writeNull();

    if (tokenLength >= 2 && tokenLength <= 7 && isPythonKeyword (juce::String::CharPointerType (buf), tokenLength))
        return TT::tokenType_keyword;
    return TT::tokenType_identifier;
}

template <typename Iterator>
static int readPythonNextToken (Iterator& source)
{
    source.skipWhitespace();

    auto firstChar = source.peekNextChar();

    switch (firstChar)
    {
        case 0:
            break;

        case '#':
            source.skipToEndOfLine();
            return TT::tokenType_comment;

        case '"':
        case '\'':
        {
            if (firstChar == '"')
            {
                juce::CodeDocument::Iterator ahead (source);
                ahead.skip();
                if (ahead.peekNextChar() == '"')
                {
                    ahead.skip();
                    if (ahead.peekNextChar() == '"')
                    {
                        source.skip();
                        source.skip();
                        source.skip();
                        skipUntilTripleQuoteClose (source, '"');
                        return TT::tokenType_string;
                    }
                }
            }
            if (firstChar == '\'')
            {
                juce::CodeDocument::Iterator ahead (source);
                ahead.skip();
                if (ahead.peekNextChar() == '\'')
                {
                    ahead.skip();
                    if (ahead.peekNextChar() == '\'')
                    {
                        source.skip();
                        source.skip();
                        source.skip();
                        skipUntilTripleQuoteClose (source, '\'');
                        return TT::tokenType_string;
                    }
                }
            }
            juce::CppTokeniserFunctions::skipQuotedString (source);
            return TT::tokenType_string;
        }

        case '0': case '1': case '2': case '3': case '4':
        case '5': case '6': case '7': case '8': case '9':
        case '.':
        {
            auto result = juce::CppTokeniserFunctions::parseNumber (source);
            if (result == TT::tokenType_error)
            {
                source.skip();
                if (firstChar == '.')
                    return TT::tokenType_punctuation;
            }
            return result;
        }

        case ',':
        case ';':
        case ':':
            source.skip();
            return TT::tokenType_punctuation;

        case '(': case ')':
        case '{': case '}':
        case '[': case ']':
            source.skip();
            return TT::tokenType_bracket;

        case '+':
            source.skip();
            juce::CppTokeniserFunctions::skipIfNextCharMatches (source, '+', '=');
            return TT::tokenType_operator;

        case '-':
        {
            source.skip();
            auto result = juce::CppTokeniserFunctions::parseNumber (source);
            if (result == TT::tokenType_error)
            {
                juce::CppTokeniserFunctions::skipIfNextCharMatches (source, '-', '=');
                return TT::tokenType_operator;
            }
            return result;
        }

        case '*': case '%':
        case '=': case '!':
            source.skip();
            juce::CppTokeniserFunctions::skipIfNextCharMatches (source, '=');
            return TT::tokenType_operator;

        case '/':
            source.skip();
            if (source.peekNextChar() == '/')
            {
                source.skipToEndOfLine();
                return TT::tokenType_comment;
            }
            juce::CppTokeniserFunctions::skipIfNextCharMatches (source, '=');
            return TT::tokenType_operator;

        case '<': case '>':
        case '|': case '&': case '^': case '~':
            source.skip();
            juce::CppTokeniserFunctions::skipIfNextCharMatches (source, firstChar);
            juce::CppTokeniserFunctions::skipIfNextCharMatches (source, '=');
            return TT::tokenType_operator;

        default:
            if (juce::CppTokeniserFunctions::isIdentifierStart (firstChar))
                return parsePythonIdentifier (source);
            source.skip();
            break;
    }

    return TT::tokenType_error;
}

static bool isJsonKeywordAscii (const char* b, int len) noexcept
{
    if (len == 4 && strncmp (b, "true", 4) == 0) return true;
    if (len == 5 && strncmp (b, "false", 5) == 0) return true;
    if (len == 4 && strncmp (b, "null", 4) == 0) return true;
    return false;
}

template <typename Iterator>
static int readJsonNextToken (Iterator& source)
{
    source.skipWhitespace();
    auto firstChar = source.peekNextChar();

    switch (firstChar)
    {
        case 0:
            break;

        case '{': case '}':
        case '[': case ']':
            source.skip();
            return TT::tokenType_bracket;

        case ':':
        case ',':
            source.skip();
            return TT::tokenType_punctuation;

        case '"':
            juce::CppTokeniserFunctions::skipQuotedString (source);
            return TT::tokenType_string;

        case '-':
        case '0': case '1': case '2': case '3': case '4':
        case '5': case '6': case '7': case '8': case '9':
        {
            auto result = juce::CppTokeniserFunctions::parseNumber (source);
            if (result == TT::tokenType_error)
            {
                source.skip();
                return TT::tokenType_error;
            }
            return result;
        }

        default:
            if (juce::CppTokeniserFunctions::isIdentifierStart (firstChar))
            {
                char buf[16] = {};
                int len = 0;
                while (juce::CppTokeniserFunctions::isIdentifierBody (source.peekNextChar()) && len < 15)
                {
                    const auto c = source.nextChar();
                    if (c > 127)
                        return TT::tokenType_error;
                    buf[len++] = (char) c;
                }
                buf[len] = 0;
                if (isJsonKeywordAscii (buf, len))
                    return TT::tokenType_keyword;
                return TT::tokenType_identifier;
            }
            source.skip();
            break;
    }

    return TT::tokenType_error;
}

} // namespace

juce::CodeEditorComponent::ColourScheme makeVsCodeDarkPlusColourScheme()
{
    using CS = juce::CodeEditorComponent::ColourScheme;
    const CS::TokenType types[] = {
        { "Error",               juce::Colour (0xfff44747) },
        { "Comment",             juce::Colour (0xff6A9955) },
        { "Keyword",             juce::Colour (0xff569CD6) },
        { "Operator",            juce::Colour (0xffD4D4D4) },
        { "Identifier",          juce::Colour (0xff9CDCFE) },
        { "Integer",             juce::Colour (0xffB5CEA8) },
        { "Float",               juce::Colour (0xffB5CEA8) },
        { "String",              juce::Colour (0xffCE9178) },
        { "Bracket",             juce::Colour (0xffD7BA7D) },
        { "Punctuation",         juce::Colour (0xffD4D4D4) },
        { "Preprocessor Text",   juce::Colour (0xffC586C0) }
    };

    juce::CodeEditorComponent::ColourScheme cs;
    for (auto& t : types)
        cs.set (t.name, t.colour);
    return cs;
}

int PythonCodeTokeniser::readNextToken (juce::CodeDocument::Iterator& source)
{
    return readPythonNextToken (source);
}

juce::CodeEditorComponent::ColourScheme PythonCodeTokeniser::getDefaultColourScheme()
{
    return makeVsCodeDarkPlusColourScheme();
}

int JsonCodeTokeniser::readNextToken (juce::CodeDocument::Iterator& source)
{
    return readJsonNextToken (source);
}

juce::CodeEditorComponent::ColourScheme JsonCodeTokeniser::getDefaultColourScheme()
{
    return makeVsCodeDarkPlusColourScheme();
}
