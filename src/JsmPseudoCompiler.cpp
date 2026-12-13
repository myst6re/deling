/****************************************************************************
 ** Deling Final Fantasy VIII Field Editor
 ** Copyright (C) 2009-2024 Arzel Jérôme <myst6re@gmail.com>
 **
 ** This program is free software: you can redistribute it and/or modify
 ** it under the terms of the GNU General Public License as published by
 ** the Free Software Foundation, either version 3 of the License, or
 ** (at your option) any later version.
 **
 ** This program is distributed in the hope that it will be useful,
 ** but WITHOUT ANY WARRANTY; without even the implied warranty of
 ** MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 ** GNU General Public License for more details.
 **
 ** You should have received a copy of the GNU General Public License
 ** along with this program.  If not, see <http://www.gnu.org/licenses/>.
 ****************************************************************************/
#include "JsmPseudoCompiler.h"
#include "files/JsmFile.h"
#include "JsmExpression.h"

QMap<QString, int> JsmPseudoCompiler::_opcodeMap;

JsmPseudoCompiler::JsmPseudoCompiler()
{
	initOpcodeMap();
}

int JsmPseudoCompiler::popCount(const JsmOpcode &op) const
{
	if (op.key() == JsmOpcode::CAL) {
		return JsmOpcodeCal(op).popCount();
	}
	// In demo files, MOVIEREADY only takes the movie number
	if (op.key() == JsmOpcode::MOVIEREADY && _opcodesVersion != JsmData::FinalOpcodes) {
		return 1;
	}
	return op.popCount();
}

void JsmPseudoCompiler::initOpcodeMap()
{
	if (!_opcodeMap.isEmpty()) return;
	for (int i = 0; i < JSM_OPCODE_COUNT; ++i) {
		_opcodeMap.insert(QString(JsmOpcode::opcodes[i]).toLower(), i);
	}

	// Names used by the executable or the wiki, when they differ
	_opcodeMap.insert("mapjump0", JsmOpcode::MAPJUMPO);
	_opcodeMap.insert("salaryoff", JsmOpcode::SARALYOFF);
	_opcodeMap.insert("salaryon", JsmOpcode::SARALYON);
	_opcodeMap.insert("salarydispoff", JsmOpcode::SARALYDISPOFF);
	_opcodeMap.insert("salarydispon", JsmOpcode::SARALYDISPON);
	_opcodeMap.insert("rfacedirsync", JsmOpcode::FACEDIRSYNC);
	_opcodeMap.insert("keysignchange", JsmOpcode::KEYSIGHNCHANGE);
	_opcodeMap.insert("disableangelo", JsmOpcode::ANGELODISABLE);
	_opcodeMap.insert("showtutorial", JsmOpcode::TUTO);

	// These opcodes have no name in the executable: their older names, before
	// they were named after the other opcodes
	_opcodeMap.insert("unknown2", JsmOpcode::LOOKDOWN);
	_opcodeMap.insert("unknown3", JsmOpcode::LOOKUP);
	_opcodeMap.insert("unknown4", JsmOpcode::DIRLOCK);
	_opcodeMap.insert("unknown10", JsmOpcode::GETMUSICPOS);
	_opcodeMap.insert("unknown11", JsmOpcode::RPCTURN);
	_opcodeMap.insert("unknown12", JsmOpcode::TURNSYNC);
	_opcodeMap.insert("unknown13", JsmOpcode::SESTATUS);
	_opcodeMap.insert("unknown15", JsmOpcode::LADDERSPEED);
	_opcodeMap.insert("unknown17", JsmOpcode::PREMAPJUMP2);
}

int JsmPseudoCompiler::resolveOpcode(const QString &name) const
{
	return _opcodeMap.value(name.toLower(), -1);
}

// ============================================================
// Tokenizer
// ============================================================

QList<JsmPseudoCompiler::Token> JsmPseudoCompiler::tokenize(
    const QString &input, QString &errorStr, int &errorLine)
{
	QList<Token> tokens;
	int i = 0, line = 1, len = input.length();

	while (i < len) {
		QChar c = input[i];

		// Skip spaces/tabs
		if (c == ' ' || c == '\t') { ++i; continue; }

		// Comments: // to end of line
		if (c == '/' && i + 1 < len && input[i + 1] == '/') {
			while (i < len && input[i] != '\n') ++i;
			continue;
		}

		// Newlines
		if (c == '\n') {
			tokens.append({Token::Newline, "\n", line});
			++line; ++i; continue;
		}
		if (c == '\r') {
			tokens.append({Token::Newline, "\n", line});
			++i;
			if (i < len && input[i] == '\n') ++i;
			++line; continue;
		}

		// Numbers: 0x hex, b binary, or decimal (the minus sign is handled by parseUnary)
		// But check if number is followed by _ (making it a variable like 474_ubyte)
		if (c.isDigit()) {
			int start = i;
			if (i + 1 < len && input[i] == '0' && (input[i + 1] == 'x' || input[i + 1] == 'X')) {
				i += 2;
				while (i < len && (input[i].isDigit() || (input[i] >= 'a' && input[i] <= 'f')
				       || (input[i] >= 'A' && input[i] <= 'F'))) ++i;
				tokens.append({Token::HexNumber, input.mid(start, i - start), line});
			} else {
				while (i < len && input[i].isDigit()) ++i;
				// Check if followed by _ making it a variable name (e.g. 474_ubyte, 1024_uword)
				if (i < len && (input[i].isLetter() || input[i] == '_')) {
					while (i < len && (input[i].isLetterOrNumber() || input[i] == '_')) ++i;
					tokens.append({Token::Identifier, input.mid(start, i - start), line});
				} else {
					tokens.append({Token::Number, input.mid(start, i - start), line});
				}
			}
			continue;
		}

		// Binary: b01010
		if (c == 'b' && i + 1 < len && (input[i + 1] == '0' || input[i + 1] == '1')) {
			int start = i; ++i;
			while (i < len && (input[i] == '0' || input[i] == '1')) ++i;
			// Check it's not an identifier continuation
			if (i < len && (input[i].isLetterOrNumber() || input[i] == '_')) {
				// It's an identifier starting with 'b'
				while (i < len && (input[i].isLetterOrNumber() || input[i] == '_')) ++i;
				tokens.append({Token::Identifier, input.mid(start, i - start), line});
			} else {
				tokens.append({Token::BinNumber, input.mid(start, i - start), line});
			}
			continue;
		}

		// Identifiers and keywords
		if (c.isLetter() || c == '_') {
			int start = i;
			while (i < len && (input[i].isLetterOrNumber() || input[i] == '_')) ++i;
			QString word = input.mid(start, i - start);
			// Check for "and" / "or" keywords
			if (word.toLower() == "and") {
				tokens.append({Token::OpLogAnd, word, line});
			} else if (word.toLower() == "or") {
				tokens.append({Token::OpLogOr, word, line});
			} else {
				tokens.append({Token::Identifier, word, line});
			}
			continue;
		}

		// Three-char compound assigns, before the two-char operators they start with
		if (i + 2 < len) {
			QString three = input.mid(i, 3);
			if (three == ">>=") { tokens.append({Token::OpRshAssign, three, line}); i += 3; continue; }
			if (three == "<<=") { tokens.append({Token::OpLshAssign, three, line}); i += 3; continue; }
		}

		// Two-char operators
		if (i + 1 < len) {
			QString two = input.mid(i, 2);
			if (two == "==") { tokens.append({Token::OpEq, two, line}); i += 2; continue; }
			if (two == "!=") { tokens.append({Token::OpNt, two, line}); i += 2; continue; }
			if (two == ">=") { tokens.append({Token::OpGe, two, line}); i += 2; continue; }
			if (two == "<=") { tokens.append({Token::OpLe, two, line}); i += 2; continue; }
			if (two == ">>") { tokens.append({Token::OpRsh, two, line}); i += 2; continue; }
			if (two == "<<") { tokens.append({Token::OpLsh, two, line}); i += 2; continue; }
			if (two == "+=") { tokens.append({Token::OpAddAssign, two, line}); i += 2; continue; }
			if (two == "-=") { tokens.append({Token::OpSubAssign, two, line}); i += 2; continue; }
			if (two == "*=") { tokens.append({Token::OpMulAssign, two, line}); i += 2; continue; }
			if (two == "/=") { tokens.append({Token::OpDivAssign, two, line}); i += 2; continue; }
			if (two == "%=") { tokens.append({Token::OpModAssign, two, line}); i += 2; continue; }
			if (two == "&=") { tokens.append({Token::OpAndAssign, two, line}); i += 2; continue; }
			if (two == "|=") { tokens.append({Token::OpOrAssign, two, line}); i += 2; continue; }
			if (two == "^=") { tokens.append({Token::OpEorAssign, two, line}); i += 2; continue; }
		}

		// Single-char operators
		if (c == '(') { tokens.append({Token::LParen, "(", line}); ++i; continue; }
		if (c == ')') { tokens.append({Token::RParen, ")", line}); ++i; continue; }
		if (c == ',') { tokens.append({Token::Comma, ",", line}); ++i; continue; }
		if (c == '.') { tokens.append({Token::Dot, ".", line}); ++i; continue; }
		if (c == '=') { tokens.append({Token::OpAssign, "=", line}); ++i; continue; }
		if (c == '>') { tokens.append({Token::OpGt, ">", line}); ++i; continue; }
		if (c == '<') { tokens.append({Token::OpLs, "<", line}); ++i; continue; }
		if (c == '+') { tokens.append({Token::OpAdd, "+", line}); ++i; continue; }
		if (c == '-') { tokens.append({Token::OpSub, "-", line}); ++i; continue; }
		if (c == '*') { tokens.append({Token::OpMul, "*", line}); ++i; continue; }
		if (c == '/') { tokens.append({Token::OpDiv, "/", line}); ++i; continue; }
		if (c == '%') { tokens.append({Token::OpMod, "%", line}); ++i; continue; }
		if (c == '&') { tokens.append({Token::OpAnd, "&", line}); ++i; continue; }
		if (c == '|') { tokens.append({Token::OpOr, "|", line}); ++i; continue; }
		if (c == '^') { tokens.append({Token::OpEor, "^", line}); ++i; continue; }
		if (c == '~') { tokens.append({Token::OpNot, "~", line}); ++i; continue; }
		if (c == '!') { tokens.append({Token::OpLogNot, "!", line}); ++i; continue; }

		errorStr = QObject::tr("Unexpected character: '%1'").arg(c);
		errorLine = line;
		return QList<Token>();
	}

	tokens.append({Token::EndOfInput, "", line});
	return tokens;
}

// ============================================================
// Parser helpers
// ============================================================

JsmPseudoCompiler::Token JsmPseudoCompiler::peek() const
{
	if (_pos < _tokens.size()) return _tokens[_pos];
	return {Token::EndOfInput, "", _currentLine};
}

JsmPseudoCompiler::Token JsmPseudoCompiler::advance()
{
	Token t = peek();
	if (_pos < _tokens.size()) {
		_currentLine = t.line;
		++_pos;
	}
	return t;
}

bool JsmPseudoCompiler::match(Token::Type type)
{
	if (peek().type == type) { advance(); return true; }
	return false;
}

bool JsmPseudoCompiler::expect(Token::Type type, QString &errorStr)
{
	if (match(type)) return true;
	errorStr = QObject::tr("Expected '%1', got '%2'")
	           .arg(type == Token::Newline ? "newline" :
	                type == Token::RParen ? ")" :
	                type == Token::LParen ? "(" :
	                type == Token::Comma ? "," : "token",
	                peek().text.isEmpty() ? "end of input" : peek().text);
	return false;
}

void JsmPseudoCompiler::skipNewlines()
{
	while (peek().type == Token::Newline) advance();
}

// ============================================================
// Main compile entry
// ============================================================

bool JsmPseudoCompiler::compile(const QString &pseudoCode, const JsmScripts &scripts, JsmData &result,
                                QString &errorStr, int &errorLine)
{
	errorStr.clear();
	errorLine = 0;

	_tokens = tokenize(pseudoCode, errorStr, errorLine);
	if (!errorStr.isEmpty()) return false;

	_pos = 0;
	_currentLine = 1;
	_argChecks.clear();
	_statementData = nullptr;
	_statementOpcodeID = 0;

	QMap<QString, qsizetype> labels;
	QMap<qsizetype, QString> gotos;

	if (!parseStatements(scripts, result, errorStr, errorLine, 0, {}, labels, gotos)) {
		return false;
	}

	return updateGotoJumps(result, errorStr, errorLine, labels, gotos)
	        && checkMissingArgs(result, errorStr, errorLine);
}

// Counts the values on the stack before each opcode, on every path of the script
// (the lowest count when several paths lead to the same opcode)
bool JsmPseudoCompiler::checkMissingArgs(const JsmData &result, QString &errorStr, int &errorLine) const
{
	if (_argChecks.isEmpty()) {
		return true;
	}

	const int unknown = INT_MAX;
	const int nbOpcode = result.nbOpcode();
	QList<int> depths(nbOpcode, unknown);
	QList<bool> reached(nbOpcode, false);
	QList<int> todo;

	auto reach = [&](int position, int depth) {
		if (position < 0 || position >= nbOpcode) {
			return;
		}
		if (!reached[position] || depth < depths[position]) {
			reached[position] = true;
			depths[position] = depth;
			todo.append(position);
		}
	};
	auto pop = [&](int depth, int count) {
		return depth == unknown ? unknown : std::max(0, depth - count);
	};

	reach(0, 0);
	while (!todo.isEmpty()) {
		const int position = todo.takeLast();
		const int depth = depths[position];
		const JsmOpcode op = result.opcode(position);
		const int key = op.key();

		if (key == JsmOpcode::JMP || key == JsmOpcode::GJMP) {
			reach(position + op.param(), depth);
		} else if (key == JsmOpcode::JPF) {
			reach(position + 1, pop(depth, 1));
			reach(position + op.param(), pop(depth, 1));
		} else if (key == JsmOpcode::RET) {
			// End of the script
		} else if (key == JsmOpcode::CAL) {
			reach(position + 1, depth == unknown ? unknown : pop(depth, popCount(op)) + 1);
		} else if (isPushOpcode(key)) {
			reach(position + 1, depth == unknown ? unknown : depth + 1);
		} else if (popCount(op) >= 0) {
			reach(position + 1, pop(depth, popCount(op)));
		} else {
			reach(position + 1, unknown);
		}
	}

	for (const ArgCheck &check : _argChecks) {
		if (check.position < nbOpcode && reached[check.position]
		        && depths[check.position] < check.popCount) {
			errorStr = QObject::tr("%1() expects %2 more argument(s): push() them before, "
			                       "on every path that leads here")
			           .arg(check.name).arg(check.popCount - check.argCount);
			errorLine = check.line;
			return false;
		}
	}

	return true;
}

bool JsmPseudoCompiler::updateGotoJumps(JsmData &result, QString &errorStr, int &errorLine,
                                        QMap<QString, qsizetype> &labels, QMap<qsizetype, QString> &gotos)
{
	QMapIterator<qsizetype, QString> itGotos(gotos);

	while (itGotos.hasNext()) {
		itGotos.next();
		qsizetype gotoPos = itGotos.key();
		const QString &label = itGotos.value();
		qsizetype labelPos = labels.value(label, -1);

		if (labelPos == -1) {
			errorStr = QObject::tr("Cannot find label %1").arg(label);
			errorLine = gotoPos + 1;
			return false;
		}

		JsmOpcode jmp = result.opcode(gotoPos);
		jmp.setParam(labelPos - gotoPos);
		result.setOpcode(gotoPos, JsmOpcode(JsmOpcode::JMP, labelPos - gotoPos));
	}

	return true;
}

// ============================================================
// Statement-level parsing
// ============================================================

bool JsmPseudoCompiler::parseStatements(const JsmScripts &scripts, JsmData &result, QString &errorStr, int &errorLine, qsizetype opcodeID,
                                        const QStringList &allowedTerminators, QMap<QString, qsizetype> &labels, QMap<qsizetype, QString> &gotos)
{
	skipNewlines();
	while (peek().type != Token::EndOfInput) {
		QString kw = peek().text.toLower();
		if (allowedTerminators.contains(kw)) break;
		// Check for block-ending keywords that aren't valid in this context
		if (kw == "end" || kw == "else" || kw == "until") {
			errorStr = QObject::tr("Unexpected '%1' in this block").arg(kw);
			errorLine = _currentLine + 1;
			return false;
		}

		if (!parseStatement(scripts, result, errorStr, opcodeID, labels, gotos)) {
			errorLine = _currentLine;
			return false;
		}
		skipNewlines();
	}
	return true;
}

bool JsmPseudoCompiler::parseStatement(const JsmScripts &scripts, JsmData &result, QString &errorStr, qsizetype opcodeID, QMap<QString, qsizetype> &labels, QMap<qsizetype, QString> &gotos)
{
	skipNewlines();
	Token t = peek();
	if (t.type == Token::EndOfInput) return true;

	QString kw = t.text.toLower();
	_statementData = &result;
	_statementOpcodeID = opcodeID;

	// Control flow keywords
	if (kw == "if") return parseIf(scripts, result, errorStr, labels, gotos, opcodeID);
	if (kw == "while") return parseWhile(scripts, result, errorStr, labels, gotos, opcodeID);
	if (kw == "wait") {
		// 'wait' is both a keyword (wait while, wait forever) and an opcode (wait(frames))
		advance(); // consume 'wait'
		if (peek().type == Token::LParen) {
			return parseFunctionCall("wait", result, errorStr, true);
		}
		// Keyword form — put back and delegate to parseWait
		--_pos;
		return parseWait(result, errorStr);
	}
	if (kw == "forever") return parseForever(scripts, result, errorStr, labels, gotos, opcodeID);
	if (kw == "repeat") return parseRepeat(scripts, result, errorStr, labels, gotos, opcodeID);
	if (kw == "ret") {
		advance();
		// Check if ret has arguments: ret(N)
		if (peek().type == Token::LParen) {
			return parseFunctionCall("ret", result, errorStr, true);
		}
		// 8 is the normal return. ret(0) is another thing: it goes back to priority 0
		// and cancels the scripts waiting at the priorities above
		result.append(JsmOpcode(JsmOpcode::RET, 8));
		return true;
	}
	if (kw == "goto") return parseGoto(result, errorStr, gotos, opcodeID);
	if (kw == "label") return parseLabel(result, errorStr, labels, opcodeID);
	// Bare push(...) only: "push" is also a common method name (Entity.push)
	if (kw == "push" && _pos + 1 < _tokens.size() && _tokens[_pos + 1].type == Token::LParen) {
		return parsePush(result, errorStr);
	}

	// Must be an identifier: could be assignment, function call, or method call
	if (t.type != Token::Identifier) {
		errorStr = QObject::tr("Expected statement, got '%1'").arg(t.text);
		return false;
	}

	Token ident = advance();
	Token next = peek();

	// Method call: entity.method(args)
	if (next.type == Token::Dot) {
		advance(); // consume dot
		if (peek().type != Token::Identifier) {
			errorStr = QObject::tr("Expected method name after '.'");
			return false;
		}
		Token methodToken = advance();
		return parseMethodCall(ident.text, methodToken.text, scripts, result, errorStr);
	}

	// Assignment: var = expr, var += expr, etc.
	if (next.type == Token::OpAssign || next.type == Token::OpAddAssign ||
	    next.type == Token::OpSubAssign || next.type == Token::OpMulAssign ||
	    next.type == Token::OpDivAssign || next.type == Token::OpModAssign ||
	    next.type == Token::OpAndAssign || next.type == Token::OpOrAssign ||
	    next.type == Token::OpEorAssign || next.type == Token::OpRshAssign ||
	    next.type == Token::OpLshAssign) {
		return parseAssignment(ident.text, result, errorStr);
	}

	// Function call: name(args)
	if (next.type == Token::LParen) {
		return parseFunctionCall(ident.text, result, errorStr, true);
	}

	// Bare opcode name with no parens (for zero-arg opcodes)
	int opcode = resolveOpcode(ident.text);
	if (opcode >= 0) {
		return emitOpcode(ident.text, opcode, QList<JsmData>(), result, errorStr);
	}

	errorStr = QObject::tr("Unknown statement: '%1'").arg(ident.text);
	return false;
}

// ============================================================
// Variable push/pop helpers
// ============================================================

// The game has 1024 bytes of saved variables, followed by 256 bytes of temporary ones.
// Above 1279, the game reads and writes the memory after them: allowed for modders.
bool JsmPseudoCompiler::checkVar(const QString &varName, int varId, int size, QString &errorStr)
{
	Q_UNUSED(size)

	if (varId < 0 || !isIn24Bits(varId)) {
		errorStr = QObject::tr("Variable out of range: '%1' (the instruction can hold 0 to 8388607)").arg(varName);
		return false;
	}

	return true;
}

bool JsmPseudoCompiler::emitPushVar(const QString &varName, JsmData &result, QString &errorStr)
{
	QString lower = varName.toLower();

	// temp_N
	if (lower.startsWith("temp_")) {
		bool ok;
		int idx = lower.mid(5).toInt(&ok);
		if (!ok || idx < 0 || idx > 7) { errorStr = QObject::tr("Invalid temp index: '%1'").arg(varName); return false; }
		result.append(JsmOpcode(JsmOpcode::PSHI_L, idx));
		return true;
	}
	// model_N
	if (lower.startsWith("model_")) {
		bool ok;
		int idx = lower.mid(6).toInt(&ok);
		if (!ok) { errorStr = QObject::tr("Invalid model index: '%1'").arg(varName); return false; }
		result.append(JsmOpcode(JsmOpcode::PSHAC, idx));
		return true;
	}
	// N_ubyte, N_uword, N_ulong, N_sbyte, N_sword, N_slong
	// or VARNAME_ubyte etc.
	QRegularExpression varRe("^(.+)_(ubyte|uword|ulong|sbyte|sword|slong)$");
	QRegularExpressionMatch m = varRe.match(lower);
	if (m.hasMatch()) {
		QString varPart = m.captured(1);
		QString typePart = m.captured(2);
		// Extract the numeric var ID (could be "123" or "123_somename")
		bool ok;
		int varId = varPart.section('_', 0, 0).toInt(&ok);
		if (!ok) varId = varPart.toInt(&ok);
		if (!ok) { errorStr = QObject::tr("Cannot resolve variable: '%1'").arg(varName); return false; }
		if (!checkVar(varName, varId, typePart.endsWith("byte") ? 1 : (typePart.endsWith("word") ? 2 : 4), errorStr)) return false;

		int opKey;
		if (typePart == "ubyte") opKey = JsmOpcode::PSHM_B;
		else if (typePart == "uword") opKey = JsmOpcode::PSHM_W;
		else if (typePart == "ulong") opKey = JsmOpcode::PSHM_L;
		else if (typePart == "sbyte") opKey = JsmOpcode::PSHSM_B;
		else if (typePart == "sword") opKey = JsmOpcode::PSHSM_W;
		else opKey = JsmOpcode::PSHSM_L;

		result.append(JsmOpcode(opKey, varId));
		return true;
	}

	errorStr = QObject::tr("Cannot resolve variable for push: '%1'. "
	                        "Use temp_N, model_N, or N_ubyte/uword/ulong/sbyte/sword/slong format.")
	           .arg(varName);
	return false;
}

bool JsmPseudoCompiler::emitPopVar(const QString &varName, JsmData &result, QString &errorStr)
{
	QString lower = varName.toLower();

	if (lower.startsWith("temp_")) {
		bool ok;
		int idx = lower.mid(5).toInt(&ok);
		if (!ok || idx < 0 || idx > 7) { errorStr = QObject::tr("Invalid temp index: '%1'").arg(varName); return false; }
		result.append(JsmOpcode(JsmOpcode::POPI_L, idx));
		return true;
	}

	QRegularExpression varRe("^(.+)_(ubyte|uword|ulong|sbyte|sword|slong)$");
	QRegularExpressionMatch m = varRe.match(lower);
	if (m.hasMatch()) {
		QString varPart = m.captured(1);
		QString typePart = m.captured(2);
		bool ok;
		int varId = varPart.section('_', 0, 0).toInt(&ok);
		if (!ok) varId = varPart.toInt(&ok);
		if (!ok) { errorStr = QObject::tr("Cannot resolve variable: '%1'").arg(varName); return false; }
		if (!checkVar(varName, varId, typePart.endsWith("byte") ? 1 : (typePart.endsWith("word") ? 2 : 4), errorStr)) return false;

		int opKey;
		if (typePart == "ubyte") opKey = JsmOpcode::POPM_B;
		else if (typePart == "uword") opKey = JsmOpcode::POPM_W;
		else if (typePart == "ulong") opKey = JsmOpcode::POPM_L;
		// Signed types still pop to unsigned storage
		else if (typePart == "sbyte") opKey = JsmOpcode::POPM_B;
		else if (typePart == "sword") opKey = JsmOpcode::POPM_W;
		else opKey = JsmOpcode::POPM_L;

		result.append(JsmOpcode(opKey, varId));
		return true;
	}

	errorStr = QObject::tr("Cannot resolve variable for assignment: '%1'. "
	                        "Use temp_N or N_ubyte/uword/ulong/sbyte/sword/slong format.")
	           .arg(varName);
	return false;
}

// ============================================================
// Assignment: var = expr, var += expr, etc.
// ============================================================

bool JsmPseudoCompiler::parseAssignment(const QString &varName, JsmData &result, QString &errorStr)
{
	Token op = advance(); // consume the assignment operator

	if (op.type == Token::OpAssign) {
		// var = expr  =>  push expr, pop var
		if (!parseExpression(result, errorStr)) return false;
		return emitPopVar(varName, result, errorStr);
	}

	// Compound assignment: var += expr  =>  push var, push expr, CAL op, pop var
	int calOp = -1;
	switch (op.type) {
	case Token::OpAddAssign: calOp = JsmOpcodeCal::ADD; break;
	case Token::OpSubAssign: calOp = JsmOpcodeCal::SUB; break;
	case Token::OpMulAssign: calOp = JsmOpcodeCal::MUL; break;
	case Token::OpDivAssign: calOp = JsmOpcodeCal::DIV; break;
	case Token::OpModAssign: calOp = JsmOpcodeCal::MOD; break;
	case Token::OpAndAssign: calOp = JsmOpcodeCal::AND; break;
	case Token::OpOrAssign:  calOp = JsmOpcodeCal::OR;  break;
	case Token::OpEorAssign: calOp = JsmOpcodeCal::EOR; break;
	case Token::OpRshAssign: calOp = JsmOpcodeCal::RSH; break;
	case Token::OpLshAssign: calOp = JsmOpcodeCal::LSH; break;
	default:
		errorStr = QObject::tr("Unknown assignment operator");
		return false;
	}

	if (!emitPushVar(varName, result, errorStr)) return false;
	if (!parseExpression(result, errorStr)) return false;
	result.append(JsmOpcode(JsmOpcode::CAL, calOp));
	return emitPopVar(varName, result, errorStr);
}

// ============================================================
// Function call: name(arg1, arg2, ...)
// ============================================================

bool JsmPseudoCompiler::parseFunctionCall(const QString &name, JsmData &result,
                                          QString &errorStr, bool isStatement)
{
	Q_UNUSED(isStatement)

	if (!expect(Token::LParen, errorStr)) return false;

	// Collect arguments into a temporary buffer
	QList<JsmData> argDatas;
	if (peek().type != Token::RParen) {
		do {
			JsmData argData;
			if (!parseExpression(argData, errorStr)) return false;
			argDatas.append(argData);
		} while (match(Token::Comma));
	}
	if (!expect(Token::RParen, errorStr)) return false;

	int opcode = resolveOpcode(name);
	if (opcode < 0) {
		errorStr = QObject::tr("Unknown function: '%1'").arg(name);
		return false;
	}

	return emitOpcode(name, opcode, argDatas, result, errorStr);
}

// Evaluate data made of numbers and CAL only
bool JsmPseudoCompiler::constantValue(const JsmData &data, int &value)
{
	QStack<JsmExpression *> stack;
	QList<JsmExpression *> expressions;
	bool ok = true;

	for (int opcodeID = 0; opcodeID < data.nbOpcode() && ok; ++opcodeID) {
		JsmOpcode op = data.opcode(opcodeID);
		if (op.key() != JsmOpcode::PSHN_L && op.key() != JsmOpcode::CAL) {
			ok = false;
			break;
		}
		JsmExpression *expression = JsmExpression::factory(&op, stack, opcodeID);
		ok = expression != nullptr;
		if (ok) {
			expressions.append(expression);
		}
	}

	if (ok && stack.size() == 1) {
		value = stack.top()->eval(&ok);
	} else {
		ok = false;
	}

	qDeleteAll(expressions);

	return ok;
}

bool JsmPseudoCompiler::emitOpcode(const QString &name, int opcode, const QList<JsmData> &argDatas,
                                   JsmData &result, QString &errorStr)
{
	// Opcodes 0x00 through 0x38 (NOP through DISCJUMP) use an inline parameter
	// encoded in the opcode word. The first argument becomes the inline param,
	// remaining arguments are pushed onto the stack.
	// Opcodes > 0x38 have no inline param — all args are stack args.
	const bool hasInlineParam = opcode <= JsmOpcode::DISCJUMP;
	// These ones ignore their inline param
	const bool isInlineParamOptional = opcode == JsmOpcode::NOP || opcode == JsmOpcode::UNUSE
	        || opcode == JsmOpcode::DEBUG || opcode == JsmOpcode::HALT;
	int firstStackArg = 0, inlineParam = 0;

	if (hasInlineParam) {
		if (!argDatas.isEmpty()) {
			if (!constantValue(argDatas.first(), inlineParam)) {
				errorStr = QObject::tr("The first argument of %1() is part of the instruction: it must be a number").arg(name);
				return false;
			}
			if (!isIn24Bits(inlineParam)) {
				errorStr = QObject::tr("Number out of range: %1").arg(inlineParam);
				return false;
			}
			firstStackArg = 1;
		} else if (!isInlineParamOptional) {
			errorStr = QObject::tr("%1() needs at least one argument").arg(name);
			return false;
		}
	}

	JsmOpcode op = hasInlineParam && (opcode != JsmOpcode::NOP || !argDatas.isEmpty())
	        ? JsmOpcode(opcode, inlineParam) : JsmOpcode(opcode);
	const qsizetype stackArgCount = argDatas.size() - firstStackArg;
	const int popCount = this->popCount(op);

	if (popCount >= 0 && stackArgCount != popCount) {
		// Missing arguments are allowed when a push() gives them before, on every path
		// (checked at the end). The argument counts of the early demo version are not all known.
		// The game also pops values that were never pushed (pop opcodes).
		const bool isPop = opcode == JsmOpcode::POPI_L || opcode == JsmOpcode::POPM_B
		        || opcode == JsmOpcode::POPM_W || opcode == JsmOpcode::POPM_L;
		const bool isStatement = &result == _statementData;
		if (stackArgCount > popCount || (!_allowMissingArgs && !isPop && !isStatement)) {
			errorStr = QObject::tr("%1() expects %2 argument(s), got %3")
			           .arg(name).arg(popCount + firstStackArg).arg(argDatas.size());
			return false;
		}
		if (!_allowMissingArgs && !isPop) {
			// Position set below, when the arguments are in result
			_argChecks.append(ArgCheck{-1, _currentLine, popCount, int(stackArgCount), name});
		}
	}

	// The decompiler inverts the stack before display, so first pushed = first displayed
	for (qsizetype i = firstStackArg; i < argDatas.size(); ++i) {
		result += argDatas[i];
	}
	if (!_argChecks.isEmpty() && _argChecks.last().position < 0) {
		_argChecks.last().position = _statementOpcodeID + result.nbOpcode();
	}
	result.append(op);

	return true;
}

bool JsmPseudoCompiler::isPushOpcode(int opcode)
{
	return opcode == JsmOpcode::CAL || opcode == JsmOpcode::PSHN_L || opcode == JsmOpcode::PSHI_L
	        || opcode == JsmOpcode::PSHM_B || opcode == JsmOpcode::PSHM_W || opcode == JsmOpcode::PSHM_L
	        || opcode == JsmOpcode::PSHSM_B || opcode == JsmOpcode::PSHSM_W || opcode == JsmOpcode::PSHSM_L
	        || opcode == JsmOpcode::PSHAC;
}

// ============================================================
// push(arg1, arg2, ...): push values for an opcode that comes later,
// eg. after an if/else whose branches push different arguments
// ============================================================

bool JsmPseudoCompiler::parsePush(JsmData &result, QString &errorStr)
{
	advance(); // consume 'push'

	if (!expect(Token::LParen, errorStr)) return false;
	if (peek().type == Token::RParen) {
		errorStr = QObject::tr("push() expects at least one value");
		return false;
	}
	do {
		if (!parseExpression(result, errorStr)) return false;
	} while (match(Token::Comma));

	return expect(Token::RParen, errorStr);
}

// ============================================================
// Method call: entity.method(priority, ...)  =>  REQ/REQSW/REQEW
// ============================================================

bool JsmPseudoCompiler::parseMethodCall(const QString &groupName, const QString &methodName,
                                        const JsmScripts &scripts,
                                        JsmData &result, QString &errorStr)
{
	if (!expect(Token::LParen, errorStr)) return false;

	// Parse arguments, but watch for SW/EW exec type identifiers
	QList<JsmData> argDatas;
	int reqOpcode = JsmOpcode::REQ;

	if (peek().type != Token::RParen) {
		do {
			// Check if this argument is an exec type modifier (SW or EW)
			if (peek().type == Token::Identifier) {
				QString upper = peek().text.toUpper();
				if (upper == "SW" || upper == "EW") {
					// Check if followed by ) or , — confirms it's a modifier, not a variable
					Token execToken = advance();
					if (peek().type == Token::RParen || peek().type == Token::Comma) {
						reqOpcode = upper == "SW" ? JsmOpcode::REQSW : JsmOpcode::REQEW;
						continue;
					}
					// Not followed by ) or , — put it back and parse as expression
					--_pos;
				}
			}
			JsmData argData;
			if (!parseExpression(argData, errorStr)) return false;
			argDatas.append(argData);
		} while (match(Token::Comma));
	}
	if (!expect(Token::RParen, errorStr)) return false;

	// Resolve entity group ID
	int groupId = scripts.findGroupIDByName(groupName);
	if (groupId < 0) {
		errorStr = QObject::tr("Cannot resolve entity '%1' to a group ID.")
					.arg(groupName);
		return false;
	}
	if (!scripts.isGroupNameUnique(groupName)) {
		errorStr = QObject::tr("Several entities are named '%1': use req(), reqsw() or reqew() with the entity ID instead.")
					.arg(groupName);
		return false;
	}
	// Resolve entity method ID
	const JsmGroup &group = scripts.group(groupId);
	int absMethodId = group.findAbsoluteMethodIDByName(methodName);
	if (absMethodId < 0) {
		errorStr = QObject::tr("Cannot resolve method '%1' to a method ID (group ID = %2).")
					.arg(methodName)
					.arg(groupId);
		return false;
	}

	if (!group.isMethodNameUnique(methodName)) {
		errorStr = QObject::tr("Entity '%1' has several methods named '%2': use req(), reqsw() or reqew() with the method ID instead.")
					.arg(groupName, methodName);
		return false;
	}
	if (argDatas.size() > 1) {
		errorStr = QObject::tr("%1.%2() expects one priority, got %3 arguments")
					.arg(groupName, methodName).arg(argDatas.size());
		return false;
	}

	// Emit: push method label, push priority, REQ/REQSW/REQEW(groupID)
	if (argDatas.isEmpty()) {
		result.append(JsmOpcode(JsmOpcode::PSHN_L, 0));
		result.append(JsmOpcode(JsmOpcode::PSHN_L, absMethodId));
	} else {
		result += argDatas[0];
		result.append(JsmOpcode(JsmOpcode::PSHN_L, absMethodId));
	}

	result.append(JsmOpcode(reqOpcode, groupId));
	return true;
}

// ============================================================
// Control flow: if/else/end, while/end, wait while, forever, repeat/until
// ============================================================

bool JsmPseudoCompiler::updateCondDataJumps(JsmData &condition, int endOfBlock, QString &errorStr)
{
	Q_UNUSED(errorStr)

	int nbOpcodes = condition.nbOpcode();
	//qDebug() << "JsmPseudoCompiler::updateCondDataJumps" << endOfBlock << nbOpcodes;

	for (int opcodeID = 0; opcodeID < nbOpcodes; ++opcodeID) {
		JsmOpcode op = condition.opcode(opcodeID);

		if ((op.key() == JsmOpcode::JPF || op.key() == JsmOpcode::JMP) && op.param() == 0xFFFFE) {
			//qDebug() << "JsmPseudoCompiler::updateCondDataJumps" << endOfBlock << opcodeID << nbOpcodes;
			op.setParam(endOfBlock + (nbOpcodes - opcodeID));
			condition.setOpcode(opcodeID, op);
		} else if (op.key() == JsmOpcode::JMP && op.param() == 0xFFFFE) {
			//qDebug() << "JsmPseudoCompiler::updateCondDataJumps" << endOfBlock << opcodeID << nbOpcodes;
			op.setParam(endOfBlock + (nbOpcodes - opcodeID));
			condition.setOpcode(opcodeID, op);
		}
	}

	return true;
}

bool JsmPseudoCompiler::parseIf(const JsmScripts &scripts, JsmData &result, QString &errorStr,
                                QMap<QString, qsizetype> &labels, QMap<qsizetype, QString> &gotos, qsizetype opcodeID)
{
	JsmData ifData;

	advance(); // consume 'if'

	// Parse condition, with its jumps if false (JPF included)
	JsmData condData;
	if (!parseJumpCondition(condData, errorStr)) return false;

	// Expect 'begin'
	skipNewlines();
	if (peek().text.toLower() != "begin") {
		errorStr = QObject::tr("Expected 'begin' after if condition");
		return false;
	}
	advance();

	opcodeID += result.nbOpcode() + condData.nbOpcode();

	// Parse if-block
	JsmData ifBlock;
	int dummy;
	if (!parseStatements(scripts, ifBlock, errorStr, dummy, opcodeID + ifData.nbOpcode(), {"end", "else", "elsif"}, labels, gotos)) return false;

	skipNewlines();
	QString kw = peek().text.toLower();
	// Number of opcodes between the end of condData and the target of its jumps if false
	int endOfIfBlockNbOpcode = 0;

	// "else if" on the same line is the same as "elsif"
	if (kw == "else" && _pos + 1 < _tokens.size() && _tokens[_pos + 1].text.toLower() == "if") {
		advance(); // consume 'else', parseIf() consumes 'if'
		kw = "elsif";
	}

	if (kw == "elsif") {
		endOfIfBlockNbOpcode = ifBlock.nbOpcode() + 1; // +1 for JMP
		ifData += ifBlock;

		JsmData elsifBlock;
		// +1 for JMP
		if (!parseIf(scripts, elsifBlock, errorStr, labels, gotos, opcodeID + ifData.nbOpcode() + 1)) return false;

		ifData.append(JsmOpcode(JsmOpcode::JMP, elsifBlock.nbOpcode() + 1));
		ifData += elsifBlock;
	} else if (kw == "else") {
		advance();
		skipNewlines();

		if (peek().text.toLower() != "begin") {
			errorStr = QObject::tr("Expected 'begin' after 'else', got '%1'").arg(peek().text.simplified());
			return false;
		} else {
			advance();
			endOfIfBlockNbOpcode = ifBlock.nbOpcode() + 1; // +1 for JMP
			ifData += ifBlock;

			// Parse else-block
			JsmData elseBlock;
			// +1 for JMP
			if (!parseStatements(scripts, elseBlock, errorStr, dummy, opcodeID + ifData.nbOpcode() + 1, {"end"}, labels, gotos)) return false;

			skipNewlines();
			if (peek().text.toLower() != "end") {
				errorStr = QObject::tr("Expected 'end' to close if/else block");
				return false;
			}
			advance();

			ifData.append(JsmOpcode(JsmOpcode::JMP, elseBlock.nbOpcode() + 1));
			ifData += elseBlock;
		}
	} else if (kw == "end") {
		endOfIfBlockNbOpcode = ifBlock.nbOpcode();
		advance();
		// Simple if without else
		ifData += ifBlock;
	} else {
		errorStr = QObject::tr("Expected 'else' or 'end' after if block, got '%1'").arg(peek().text);
		return false;
	}

	if (!updateCondDataJumps(condData, endOfIfBlockNbOpcode, errorStr)) {
		return false;
	}

	result += condData;
	result += ifData;

	return true;
}

bool JsmPseudoCompiler::parseWhile(const JsmScripts &scripts, JsmData &result, QString &errorStr,
                                   QMap<QString, qsizetype> &labels, QMap<qsizetype, QString> &gotos, qsizetype opcodeID)
{
	advance(); // consume 'while'

	// Condition, with its jumps if false (JPF included)
	JsmData condData;
	if (!parseJumpCondition(condData, errorStr)) return false;

	int condSize = condData.nbOpcode();

	skipNewlines();
	if (peek().text.toLower() != "begin") {
		// "while <cond>" without begin = wait while (single-line)
		// Emit: condition, JMP back to condition
		if (!updateCondDataJumps(condData, 1, errorStr)) {
			return false;
		}
		result += condData;
		result.append(JsmOpcode(JsmOpcode::JMP, -condSize));
		return true;
	}
	advance(); // consume 'begin'

	JsmData bodyBlock;
	int dummy;
	if (!parseStatements(scripts, bodyBlock, errorStr, dummy, opcodeID + result.nbOpcode() + condSize, {"end"}, labels, gotos)) return false;

	skipNewlines();
	if (peek().text.toLower() != "end") {
		errorStr = QObject::tr("Expected 'end' to close while block");
		return false;
	}
	advance();

	int bodySize = bodyBlock.nbOpcode();

	// +1 for JMP back
	if (!updateCondDataJumps(condData, bodySize + 1, errorStr)) {
		return false;
	}

	// Emit: condition, body, JMP back to condition
	result += condData;
	result += bodyBlock;
	result.append(JsmOpcode(JsmOpcode::JMP, -(condSize + bodySize)));

	return true;
}

bool JsmPseudoCompiler::parseWait(JsmData &result, QString &errorStr)
{
	advance(); // consume 'wait'

	skipNewlines();
	QString kw = peek().text.toLower();

	if (kw == "while") {
		advance(); // consume 'while'
		JsmData condData;
		if (!parseJumpCondition(condData, errorStr)) return false;

		if (!updateCondDataJumps(condData, 1, errorStr)) {
			return false;
		}

		// wait while <cond> = empty-body while loop
		int condSize = condData.nbOpcode();
		result += condData;
		result.append(JsmOpcode(JsmOpcode::JMP, -condSize));
		return true;
	}

	if (kw == "forever") {
		advance(); // consume 'forever'
		// wait forever = while(1) with empty body
		result.append(JsmOpcode(JsmOpcode::PSHN_L, 1));
		result.append(JsmOpcode(JsmOpcode::JPF, 2));
		result.append(JsmOpcode(JsmOpcode::JMP, -2));
		return true;
	}

	errorStr = QObject::tr("Expected 'while' or 'forever' after 'wait'");
	return false;
}

bool JsmPseudoCompiler::parseForever(const JsmScripts &scripts, JsmData &result, QString &errorStr,
                                     QMap<QString, qsizetype> &labels, QMap<qsizetype, QString> &gotos, qsizetype opcodeID)
{
	advance(); // consume 'forever'

	skipNewlines();

	JsmData bodyBlock;
	int dummy;
	if (!parseStatements(scripts, bodyBlock, errorStr, dummy, opcodeID + result.nbOpcode() + 2, {"end"}, labels, gotos)) return false;

	skipNewlines();
	if (peek().text.toLower() != "end") {
		errorStr = QObject::tr("Expected 'end' to close forever block");
		return false;
	}
	advance();

	// forever begin ... end = while(1) begin ... end
	int bodySize = bodyBlock.nbOpcode();
	result.append(JsmOpcode(JsmOpcode::PSHN_L, 1));
	result.append(JsmOpcode(JsmOpcode::JPF, bodySize + 2));
	result += bodyBlock;
	result.append(JsmOpcode(JsmOpcode::JMP, -(bodySize + 2)));
	return true;
}

bool JsmPseudoCompiler::parseRepeat(const JsmScripts &scripts, JsmData &result, QString &errorStr,
                                    QMap<QString, qsizetype> &labels, QMap<qsizetype, QString> &gotos, qsizetype opcodeID)
{
	advance(); // consume 'repeat'

	JsmData bodyBlock;
	int dummy;
	if (!parseStatements(scripts, bodyBlock, errorStr, dummy, opcodeID + result.nbOpcode(), {"until"}, labels, gotos)) return false;

	skipNewlines();
	if (peek().text.toLower() != "until") {
		errorStr = QObject::tr("Expected 'until' to close repeat block");
		return false;
	}
	advance();
	int bodySize = bodyBlock.nbOpcode();
	result += bodyBlock;

	JsmData condData;
	if (!parseJumpCondition(condData, errorStr)) return false;

	int condSize = condData.nbOpcode();
	if (!updateCondDataJumps(condData, -(bodySize + condSize), errorStr)) {
		return false;
	}

	skipNewlines();
	if (peek().text.toLower() == "end") {
		advance();
	}

	// repeat ... until <cond> end
	// Emit: body, condition (its jumps if false go back to body start)
	result += condData;

	return true;
}

bool JsmPseudoCompiler::parseGoto(JsmData &result, QString &errorStr, QMap<qsizetype, QString> &gotos, qsizetype opcodeID)
{
	advance(); // consume 'goto'
	skipNewlines();

	if (peek().type != Token::Identifier && peek().type != Token::Number) {
		errorStr = QObject::tr("Expected an identifier after a goto instruction");
		return false;
	}

	gotos.insert(opcodeID + result.nbOpcode(), peek().text);
	result.append(JsmOpcode(JsmOpcode::JMP, 0xFFFFF));
	advance();

	return true;
}

bool JsmPseudoCompiler::parseLabel(JsmData &result, QString &errorStr, QMap<QString, qsizetype> &labels, qsizetype opcodeID)
{
	advance(); // consume 'label'
	skipNewlines();

	if (peek().type != Token::Identifier && peek().type != Token::Number) {
		errorStr = QObject::tr("Expected an identifier after a label instruction");
		return false;
	}

	if (labels.contains(peek().text)) {
		errorStr = QObject::tr("Label %1 is defined twice").arg(peek().text);
		return false;
	}
	labels.insert(peek().text, opcodeID + result.nbOpcode());
	advance();

	return true;
}

// ============================================================
// Expression parsing (recursive descent with precedence)
// ============================================================

bool JsmPseudoCompiler::parseCondition(JsmData &result, QString &errorStr)
{
	return parseLogicalOr(result, errorStr);
}

bool JsmPseudoCompiler::parseJumpCondition(JsmData &result, QString &errorStr)
{
	const int savedPos = _pos, savedLine = _currentLine;
	JsmData condition;

	do {
		if (!parseJumpConditionTerm(condition, errorStr)) return false;
	} while (match(Token::OpLogAnd));

	if (peek().type == Token::OpLogOr) {
		// Compute the whole condition, then do a single jump
		_pos = savedPos;
		_currentLine = savedLine;
		condition = JsmData();
		if (!parseLogicalOr(condition, errorStr)) return false;
		condition.append(JsmOpcode(JsmOpcode::JPF, 0xFFFFE));
	}

	result += condition;

	return true;
}

bool JsmPseudoCompiler::isJumpConditionTermEnd() const
{
	const Token t = peek();

	switch (t.type) {
	case Token::OpLogAnd:
	case Token::OpLogOr:
	case Token::RParen:
	case Token::Newline:
	case Token::EndOfInput:
		return true;
	case Token::Identifier:
		// until <cond> end
		return t.text.toLower() == "begin" || t.text.toLower() == "end";
	default:
		break;
	}

	return false;
}

bool JsmPseudoCompiler::parseJumpConditionTerm(JsmData &result, QString &errorStr)
{
	const Token::Type type = peek().type;

	// "!term" or "(term and ...)", only when it is the whole term (eg. not "!a == b")
	if (type == Token::OpLogNot || type == Token::LParen) {
		const int savedPos = _pos, savedLine = _currentLine;
		JsmData termData;
		bool ok;

		advance(); // consume '!' or '('

		if (type == Token::LParen) {
			ok = parseJumpCondition(termData, errorStr) && expect(Token::RParen, errorStr);
		} else if (peek().type == Token::LParen) {
			advance();
			ok = parseJumpCondition(termData, errorStr) && expect(Token::RParen, errorStr);
		} else {
			ok = parseUnary(termData, errorStr);
			if (ok) {
				termData.append(JsmOpcode(JsmOpcode::JPF, 0xFFFFE));
			}
		}

		if (ok && isJumpConditionTermEnd()) {
			if (type == Token::OpLogNot) {
				// Jumps if false of the negated term go after the JMP
				if (!updateCondDataJumps(termData, 1, errorStr)) return false;
				termData.append(JsmOpcode(JsmOpcode::JMP, 0xFFFFE));
			}
			result += termData;
			return true;
		}

		// Not the whole term: parse it as an expression
		_pos = savedPos;
		_currentLine = savedLine;
		errorStr.clear();
	}

	if (!parseBitwiseOr(result, errorStr)) return false;
	result.append(JsmOpcode(JsmOpcode::JPF, 0xFFFFE));

	return true;
}

// "and" and "or" as values (eg. "x = (a and b)" or "(a and b) == 0"): there is no jump, so
// both sides are computed. Conditions use parseJumpCondition() instead, except around an "or".
bool JsmPseudoCompiler::parseLogicalOr(JsmData &result, QString &errorStr)
{
	return parseLogicalOperators(result, errorStr, true);
}

bool JsmPseudoCompiler::parseLogicalAnd(JsmData &result, QString &errorStr)
{
	return parseLogicalOperators(result, errorStr, false);
}

bool JsmPseudoCompiler::parseLogicalOperators(JsmData &result, QString &errorStr, bool isOr)
{
	const Token::Type type = isOr ? Token::OpLogOr : Token::OpLogAnd;
	JsmData left;

	if (!(isOr ? parseLogicalAnd(left, errorStr) : parseBitwiseOr(left, errorStr))) return false;
	if (peek().type == type) {
		// The game only has bitwise operators: they need 0 or 1 on both sides
		toBoolean(left);
	}
	while (match(type)) {
		JsmData right;
		if (!(isOr ? parseLogicalAnd(right, errorStr) : parseBitwiseOr(right, errorStr))) return false;
		toBoolean(right);
		left += right;
		left.append(JsmOpcode(JsmOpcode::CAL, isOr ? JsmOpcodeCal::OR : JsmOpcodeCal::AND));
	}
	result += left;

	return true;
}

// Turn any value into 0 or 1, comparisons already are
void JsmPseudoCompiler::toBoolean(JsmData &data)
{
	if (data.nbOpcode() > 0) {
		JsmOpcode last = data.opcode(data.nbOpcode() - 1);
		if (last.key() == JsmOpcode::CAL && last.param() >= JsmOpcodeCal::EQ && last.param() <= JsmOpcodeCal::NT) {
			return;
		}
	}
	data.append(JsmOpcode(JsmOpcode::PSHN_L, 0));
	data.append(JsmOpcode(JsmOpcode::CAL, JsmOpcodeCal::NT));
}

bool JsmPseudoCompiler::parseExpression(JsmData &result, QString &errorStr)
{
	return parseBitwiseOr(result, errorStr);
}

bool JsmPseudoCompiler::parseBitwiseOr(JsmData &result, QString &errorStr)
{
	if (!parseBitwiseEor(result, errorStr)) return false;
	while (peek().type == Token::OpOr) {
		advance();
		JsmData right;
		if (!parseBitwiseEor(right, errorStr)) return false;
		result += right;
		result.append(JsmOpcode(JsmOpcode::CAL, JsmOpcodeCal::OR));
	}
	return true;
}

bool JsmPseudoCompiler::parseBitwiseEor(JsmData &result, QString &errorStr)
{
	if (!parseBitwiseAnd(result, errorStr)) return false;
	while (peek().type == Token::OpEor) {
		advance();
		JsmData right;
		if (!parseBitwiseAnd(right, errorStr)) return false;
		result += right;
		result.append(JsmOpcode(JsmOpcode::CAL, JsmOpcodeCal::EOR));
	}
	return true;
}

bool JsmPseudoCompiler::parseBitwiseAnd(JsmData &result, QString &errorStr)
{
	if (!parseEquality(result, errorStr)) return false;
	while (peek().type == Token::OpAnd) {
		advance();
		JsmData right;
		if (!parseEquality(right, errorStr)) return false;
		result += right;
		result.append(JsmOpcode(JsmOpcode::CAL, JsmOpcodeCal::AND));
	}
	return true;
}

bool JsmPseudoCompiler::parseEquality(JsmData &result, QString &errorStr)
{
	if (!parseRelational(result, errorStr)) return false;
	while (peek().type == Token::OpEq || peek().type == Token::OpNt) {
		Token op = advance();
		JsmData right;
		if (!parseRelational(right, errorStr)) return false;
		result += right;
		result.append(JsmOpcode(JsmOpcode::CAL, op.type == Token::OpEq ? JsmOpcodeCal::EQ : JsmOpcodeCal::NT));
	}
	return true;
}

bool JsmPseudoCompiler::parseRelational(JsmData &result, QString &errorStr)
{
	if (!parseShift(result, errorStr)) return false;
	while (peek().type == Token::OpGt || peek().type == Token::OpGe ||
	       peek().type == Token::OpLs || peek().type == Token::OpLe) {
		Token op = advance();
		JsmData right;
		if (!parseShift(right, errorStr)) return false;
		result += right;
		int calOp;
		switch (op.type) {
		case Token::OpGt: calOp = JsmOpcodeCal::GT; break;
		case Token::OpGe: calOp = JsmOpcodeCal::GE; break;
		case Token::OpLs: calOp = JsmOpcodeCal::LS; break;
		default:          calOp = JsmOpcodeCal::LE; break;
		}
		result.append(JsmOpcode(JsmOpcode::CAL, calOp));
	}
	return true;
}

bool JsmPseudoCompiler::parseShift(JsmData &result, QString &errorStr)
{
	if (!parseAdditive(result, errorStr)) return false;
	while (peek().type == Token::OpRsh || peek().type == Token::OpLsh) {
		Token op = advance();
		JsmData right;
		if (!parseAdditive(right, errorStr)) return false;
		result += right;
		result.append(JsmOpcode(JsmOpcode::CAL, op.type == Token::OpRsh ? JsmOpcodeCal::RSH : JsmOpcodeCal::LSH));
	}
	return true;
}

bool JsmPseudoCompiler::parseAdditive(JsmData &result, QString &errorStr)
{
	if (!parseMultiplicative(result, errorStr)) return false;
	while (peek().type == Token::OpAdd || peek().type == Token::OpSub) {
		Token op = advance();
		JsmData right;
		if (!parseMultiplicative(right, errorStr)) return false;
		result += right;
		result.append(JsmOpcode(JsmOpcode::CAL, op.type == Token::OpAdd ? JsmOpcodeCal::ADD : JsmOpcodeCal::SUB));
	}
	return true;
}

bool JsmPseudoCompiler::parseMultiplicative(JsmData &result, QString &errorStr)
{
	if (!parseUnary(result, errorStr)) return false;
	while (peek().type == Token::OpMul || peek().type == Token::OpDiv || peek().type == Token::OpMod) {
		Token op = advance();
		JsmData right;
		if (!parseUnary(right, errorStr)) return false;
		result += right;
		int calOp;
		switch (op.type) {
		case Token::OpMul: calOp = JsmOpcodeCal::MUL; break;
		case Token::OpDiv: calOp = JsmOpcodeCal::DIV; break;
		default:           calOp = JsmOpcodeCal::MOD; break;
		}
		result.append(JsmOpcode(JsmOpcode::CAL, calOp));
	}
	return true;
}

bool JsmPseudoCompiler::parseUnary(JsmData &result, QString &errorStr)
{
	if (peek().type == Token::OpSub) {
		advance();
		if (peek().type == Token::Number || peek().type == Token::HexNumber || peek().type == Token::BinNumber) {
			return parseNumber(result, errorStr, true);
		}
		if (!parseUnary(result, errorStr)) return false;
		result.append(JsmOpcode(JsmOpcode::CAL, JsmOpcodeCal::MIN)); // negate
		return true;
	}
	if (peek().type == Token::OpNot) {
		advance();
		if (!parseUnary(result, errorStr)) return false;
		result.append(JsmOpcode(JsmOpcode::CAL, JsmOpcodeCal::NOT)); // bitwise
		return true;
	}
	if (peek().type == Token::OpLogNot) {
		advance();
		if (!parseUnary(result, errorStr)) return false;
		// Logical not: compare with 0 using EQ
		result.append(JsmOpcode(JsmOpcode::PSHN_L, 0));
		result.append(JsmOpcode(JsmOpcode::CAL, 6)); // EQ
		return true;
	}
	return parsePrimary(result, errorStr);
}

bool JsmPseudoCompiler::isIn24Bits(qint64 value)
{
	// The game extends the sign of the 24 bits stored in the instruction
	return value >= -0x800000 && value <= 0x7FFFFF;
}

bool JsmPseudoCompiler::parseNumber(JsmData &result, QString &errorStr, bool negative)
{
	const Token t = advance();
	bool ok;
	qint64 value;

	if (t.type == Token::HexNumber) {
		value = t.text.toLongLong(&ok, 16);
		// Negative numbers are displayed on 32 bits by the decompiler (eg. 0xFFFFFFFB)
		if (ok && value >= 0xFF800000LL && value <= 0xFFFFFFFFLL) {
			value -= 0x100000000LL;
		}
	} else if (t.type == Token::BinNumber) {
		value = t.text.mid(1).toLongLong(&ok, 2); // skip 'b' prefix
	} else {
		value = t.text.toLongLong(&ok);
	}

	if (negative) {
		value = -value;
	}

	if (!ok || !isIn24Bits(value)) {
		errorStr = QObject::tr("Number out of range: %1%2 (numbers go from -8388608 to 8388607)")
		           .arg(negative ? "-" : "", t.text);
		return false;
	}

	result.append(JsmOpcode(JsmOpcode::PSHN_L, int(value)));
	return true;
}

bool JsmPseudoCompiler::parsePrimary(JsmData &result, QString &errorStr)
{
	Token t = peek();

	// Parenthesized expression
	if (t.type == Token::LParen) {
		advance();
		if (!parseCondition(result, errorStr)) return false;
		return expect(Token::RParen, errorStr);
	}

	// Numeric literals
	if (t.type == Token::Number || t.type == Token::HexNumber || t.type == Token::BinNumber) {
		return parseNumber(result, errorStr, false);
	}

	// Identifier: variable, function call, or named constant
	if (t.type == Token::Identifier) {
		Token ident = advance();
		QString lower = ident.text.toLower();

		// Named constants from pseudo-code: text_N, map_N, item_N, magic_N
		// These are just numeric values in the opcode stream
		QRegularExpression constRe("^(text|map|item|magic|chara)_(\\d+)$");
		QRegularExpressionMatch cm = constRe.match(lower);
		if (cm.hasMatch()) {
			bool ok;
			int val = cm.captured(2).toInt(&ok);
			if (!ok || !isIn24Bits(val)) {
				errorStr = QObject::tr("Number out of range: %1").arg(ident.text);
				return false;
			}
			result.append(JsmOpcode(JsmOpcode::PSHN_L, val));
			return true;
		}

		// Parameters of the opcodes the decompiler cannot display otherwise: popm_b(VAR1024), cal(EQ)
		QRegularExpression paramRe("^(var|temp|model)(\\d+)$");
		QRegularExpressionMatch pm = paramRe.match(lower);
		if (pm.hasMatch()) {
			result.append(JsmOpcode(JsmOpcode::PSHN_L, pm.captured(2).toInt()));
			return true;
		}
		for (int calOp = 0; calOp < 18; ++calOp) {
			if (lower == QString(JsmOpcodeCal::cal_table[calOp]).toLower()) {
				result.append(JsmOpcode(JsmOpcode::PSHN_L, calOp));
				return true;
			}
		}

		// Key constants
		if (lower == "keyl1") { result.append(JsmOpcode(JsmOpcode::PSHN_L, 0x4)); return true; }
		if (lower == "keyr1") { result.append(JsmOpcode(JsmOpcode::PSHN_L, 0x8)); return true; }
		if (lower == "keyl2") { result.append(JsmOpcode(JsmOpcode::PSHN_L, 0x1)); return true; }
		if (lower == "keyr2") { result.append(JsmOpcode(JsmOpcode::PSHN_L, 0x2)); return true; }
		if (lower == "keycancel") { result.append(JsmOpcode(JsmOpcode::PSHN_L, 0x10)); return true; }
		if (lower == "keymenu") { result.append(JsmOpcode(JsmOpcode::PSHN_L, 0x20)); return true; }
		if (lower == "keychoose") { result.append(JsmOpcode(JsmOpcode::PSHN_L, 0x40)); return true; }
		if (lower == "keycard") { result.append(JsmOpcode(JsmOpcode::PSHN_L, 0x80)); return true; }
		if (lower == "keyselect") { result.append(JsmOpcode(JsmOpcode::PSHN_L, 0x100)); return true; }
		if (lower == "keystart") { result.append(JsmOpcode(JsmOpcode::PSHN_L, 0x800)); return true; }
		if (lower == "keyup") { result.append(JsmOpcode(JsmOpcode::PSHN_L, 0x1000)); return true; }
		if (lower == "keyright") { result.append(JsmOpcode(JsmOpcode::PSHN_L, 0x2000)); return true; }
		if (lower == "keydown") { result.append(JsmOpcode(JsmOpcode::PSHN_L, 0x4000)); return true; }
		if (lower == "keyleft") { result.append(JsmOpcode(JsmOpcode::PSHN_L, 0x8000)); return true; }

		// Character name constants
		if (lower == "squall") { result.append(JsmOpcode(JsmOpcode::PSHN_L, 0)); return true; }
		if (lower == "zell") { result.append(JsmOpcode(JsmOpcode::PSHN_L, 1)); return true; }
		if (lower == "irvine") { result.append(JsmOpcode(JsmOpcode::PSHN_L, 2)); return true; }
		if (lower == "quistis") { result.append(JsmOpcode(JsmOpcode::PSHN_L, 3)); return true; }
		if (lower == "rinoa") { result.append(JsmOpcode(JsmOpcode::PSHN_L, 4)); return true; }
		if (lower == "selphie") { result.append(JsmOpcode(JsmOpcode::PSHN_L, 5)); return true; }
		if (lower == "seifer") { result.append(JsmOpcode(JsmOpcode::PSHN_L, 6)); return true; }
		if (lower == "edea") { result.append(JsmOpcode(JsmOpcode::PSHN_L, 7)); return true; }
		if (lower == "laguna") { result.append(JsmOpcode(JsmOpcode::PSHN_L, 8)); return true; }
		if (lower == "kiros") { result.append(JsmOpcode(JsmOpcode::PSHN_L, 9)); return true; }
		if (lower == "ward") { result.append(JsmOpcode(JsmOpcode::PSHN_L, 10)); return true; }

		// Function call
		if (peek().type == Token::LParen) {
			const int opcode = resolveOpcode(ident.text);
			if (opcode >= 0 && !isPushOpcode(opcode)) {
				errorStr = QObject::tr("%1() cannot be used as a value. Call it before, its result (if any) is in temp_0").arg(ident.text);
				return false;
			}
			return parseFunctionCall(ident.text, result, errorStr, false);
		}

		// Variable reference
		return emitPushVar(ident.text, result, errorStr);
	}

	errorStr = QObject::tr("Unexpected token: '%1'").arg(t.text.isEmpty() ? "end of input" : t.text);
	return false;
}
