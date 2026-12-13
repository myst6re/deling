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
#pragma once

#include <QtCore>
#include "JsmData.h"
#include "JsmOpcode.h"
#include "JsmScripts.h"

class JsmPseudoCompiler
{
public:
	JsmPseudoCompiler();

	// Opcodes and their argument counts depend on the version of the file
	void setOpcodesVersion(JsmData::OpcodesVersion version) {
		_opcodesVersion = version;
		// The argument counts of the early demo version are not all known
		_allowMissingArgs = version == JsmData::EarlyDemoOpcodes;
	}
	bool compile(const QString &pseudoCode, const JsmScripts &scripts, JsmData &result, QString &errorStr, int &errorLine);

private:
	struct Token {
		enum Type {
			Identifier, Number, HexNumber, BinNumber,
			LParen, RParen, Comma, Dot,
			OpAssign, OpAddAssign, OpSubAssign, OpMulAssign, OpDivAssign,
			OpModAssign, OpAndAssign, OpOrAssign, OpEorAssign, OpRshAssign, OpLshAssign,
			OpEq, OpNt, OpGt, OpGe, OpLs, OpLe,
			OpAdd, OpSub, OpMul, OpDiv, OpMod,
			OpAnd, OpOr, OpEor, OpNot, OpRsh, OpLsh,
			OpLogAnd, OpLogOr, OpLogNot,
			Newline, EndOfInput
		};
		Type type;
		QString text;
		int line;
	};

	// Lexer
	QList<Token> tokenize(const QString &input, QString &errorStr, int &errorLine);

	// Parser state
	QList<Token> _tokens;
	int _pos;
	int _currentLine;
	bool _allowMissingArgs = false;
	JsmData::OpcodesVersion _opcodesVersion = JsmData::FinalOpcodes;
	int popCount(const JsmOpcode &op) const;
	// Opcodes called with less arguments than they need: the missing ones must be
	// pushed before (push()), on every path that leads to them
	struct ArgCheck {
		qsizetype position;
		int line, popCount, argCount;
		QString name;
	};
	QList<ArgCheck> _argChecks;
	// Buffer of the statement being parsed, and the position of its first opcode in the script
	const JsmData *_statementData;
	qsizetype _statementOpcodeID;
	bool checkMissingArgs(const JsmData &result, QString &errorStr, int &errorLine) const;

	Token peek() const;
	Token advance();
	bool match(Token::Type type);
	bool expect(Token::Type type, QString &errorStr);
	void skipNewlines();

	// Parser — statement level
	bool updateCondDataJumps(JsmData &condition, int endOfBlock, QString &errorStr);
	bool parseStatements(const JsmScripts &scripts, JsmData &result, QString &errorStr, int &errorLine, qsizetype opcodeID,
	                     const QStringList &allowedTerminators, QMap<QString, qsizetype> &labels,
	                     QMap<qsizetype, QString> &gotos);
	bool parseStatement(const JsmScripts &scripts, JsmData &result, QString &errorStr, qsizetype opcodeID,
	                    QMap<QString, qsizetype> &labels, QMap<qsizetype, QString> &gotos);
	bool parseIf(const JsmScripts &scripts, JsmData &result, QString &errorStr,
                 QMap<QString, qsizetype> &labels, QMap<qsizetype, QString> &gotos, qsizetype opcodeID);
	bool parseWhile(const JsmScripts &scripts, JsmData &result, QString &errorStr,
                    QMap<QString, qsizetype> &labels, QMap<qsizetype, QString> &gotos, qsizetype opcodeID);
	bool parseWait(JsmData &result, QString &errorStr);
	bool parseForever(const JsmScripts &scripts, JsmData &result, QString &errorStr,
                      QMap<QString, qsizetype> &labels, QMap<qsizetype, QString> &gotos, qsizetype opcodeID);
	bool parseRepeat(const JsmScripts &scripts, JsmData &result, QString &errorStr,
                     QMap<QString, qsizetype> &labels, QMap<qsizetype, QString> &gotos, qsizetype opcodeID);
	bool parseGoto(JsmData &result, QString &errorStr, QMap<qsizetype, QString> &gotos, qsizetype opcodeID);
	bool parseLabel(JsmData &result, QString &errorStr, QMap<QString, qsizetype> &labels, qsizetype opcodeID);

	// Parser — expression level (for conditions and arguments)
	bool parseCondition(JsmData &result, QString &errorStr);
	bool parseJumpCondition(JsmData &result, QString &errorStr);
	bool parseJumpConditionTerm(JsmData &result, QString &errorStr);
	bool isJumpConditionTermEnd() const;
	bool parseLogicalOr(JsmData &result, QString &errorStr);
	bool parseLogicalAnd(JsmData &result, QString &errorStr);
	bool parseLogicalOperators(JsmData &result, QString &errorStr, bool isOr);
	bool parseExpression(JsmData &result, QString &errorStr);
	bool parseBitwiseOr(JsmData &result, QString &errorStr);
	bool parseBitwiseEor(JsmData &result, QString &errorStr);
	bool parseBitwiseAnd(JsmData &result, QString &errorStr);
	bool parseEquality(JsmData &result, QString &errorStr);
	bool parseRelational(JsmData &result, QString &errorStr);
	bool parseShift(JsmData &result, QString &errorStr);
	bool parseAdditive(JsmData &result, QString &errorStr);
	bool parseMultiplicative(JsmData &result, QString &errorStr);
	bool parseUnary(JsmData &result, QString &errorStr);
	bool parsePrimary(JsmData &result, QString &errorStr);
	bool parseNumber(JsmData &result, QString &errorStr, bool negative);

	// Helpers
	bool parseAssignment(const QString &varName, JsmData &result, QString &errorStr);
	bool parseFunctionCall(const QString &name, JsmData &result, QString &errorStr, bool isStatement);
	bool parsePush(JsmData &result, QString &errorStr);
	bool emitOpcode(const QString &name, int opcode, const QList<JsmData> &argDatas,
	                JsmData &result, QString &errorStr);
	static bool constantValue(const JsmData &data, int &value);
	static bool isIn24Bits(qint64 value);
	static bool isPushOpcode(int opcode);
	static void toBoolean(JsmData &data);
	static bool checkVar(const QString &varName, int varId, int size, QString &errorStr);
	bool parseMethodCall(const QString &groupName, const QString &methodName, const JsmScripts &scripts,
	                     JsmData &result, QString &errorStr);
	bool emitPushVar(const QString &varName, JsmData &result, QString &errorStr);
	bool emitPopVar(const QString &varName, JsmData &result, QString &errorStr);
	int resolveOpcode(const QString &name) const;
	bool updateGotoJumps(JsmData &result, QString &errorStr, int &errorLine,
	                     QMap<QString, qsizetype> &labels, QMap<qsizetype, QString> &gotos);

	static QMap<QString, int> _opcodeMap;
	static void initOpcodeMap();
};
