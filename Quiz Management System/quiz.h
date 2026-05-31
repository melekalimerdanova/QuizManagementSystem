#pragma once
#include <string>
#include <vector>
#include <fstream>
#include <sstream>
#include <iostream>
#include <cctype>

using namespace std;

class JsonParser {
public:
    static void trimWhitespace(const string& text, size_t& cursor) {
        while (cursor < text.size() && (text[cursor] == ' ' || text[cursor] == '\t' || text[cursor] == '\n' || text[cursor] == '\r')) {
            cursor++;
        }
    }

    static string parseJsonObject(const string& text, size_t& cursor) {
        trimWhitespace(text, cursor);
        if (cursor >= text.size() || text[cursor] != '{') return "";
        size_t startIdx = cursor;
        int depth = 0;
        while (cursor < text.size()) {
            if (text[cursor] == '{') depth++;
            else if (text[cursor] == '}') {
                depth--;
                if (depth == 0) {
                    cursor++;
                    return text.substr(startIdx, cursor - startIdx);
                }
            }
            cursor++;
        }
        return "";
    }

    static string getValueByKey(const string& jsonStr, const string& key) {
        size_t targetPos = jsonStr.find("\"" + key + "\"");
        if (targetPos == string::npos) return "";
        targetPos = jsonStr.find(":", targetPos);
        if (targetPos == string::npos) return "";
        targetPos++;

        size_t idx = targetPos;
        trimWhitespace(jsonStr, idx);
        if (idx >= jsonStr.size()) return "";

        if (jsonStr[idx] == '"') {
            idx++;
            size_t start = idx;
            while (idx < jsonStr.size() && jsonStr[idx] != '"') idx++;
            return jsonStr.substr(start, idx - start);
        }
        else {
            size_t start = idx;
            while (idx < jsonStr.size() && jsonStr[idx] != ',' && jsonStr[idx] != '}' && jsonStr[idx] != '\n' && jsonStr[idx] != ' ') idx++;
            return jsonStr.substr(start, idx - start);
        }
    }

    static string wrapInQuotes(const string& val) {
        return "\"" + val + "\"";
    }

    static string loadFileContents(const string& path) {
        ifstream stream(path);
        if (!stream.is_open()) return "";
        stringstream sstr;
        sstr << stream.rdbuf();
        return sstr.str();
    }

    static void writeToFile(const string& path, const string& data) {
        ofstream stream(path);
        if (stream.is_open()) {
            stream << data;
        }
    }

    static int safeStoi(const string& str) {
        if (str.empty()) return 0;
        string clean = "";
        for (char c : str) {
            if (isdigit(c) || c == '-') clean += c;
        }
        if (clean.empty() || clean == "-") return 0;
        return stoi(clean);
    }
};

class Question {
private:
    string questionText;
    vector<string> variants;
    int rightAnswerIdx;

public:
    Question() : rightAnswerIdx(0) {}
    Question(const string& txt, const vector<string>& vars, int rIdx)
        : questionText(txt), variants(vars), rightAnswerIdx(rIdx) {
    }

    string getText() const { return questionText; }
    vector<string> getOptions() const { return variants; }
    int getCorrectIndex() const { return rightAnswerIdx; }
};

class Quiz {
private:
    int quizId;
    string quizTitle;
    vector<Question> taskList;

public:
    Quiz() : quizId(0) {}
    Quiz(int id, const string& t) : quizId(id), quizTitle(t) {}

    int getId() const { return quizId; }
    const string& getTitle() const { return quizTitle; }
    const vector<Question>& getQuestions() const { return taskList; }
    void appendQuestion(const Question& q) { taskList.push_back(q); }
};

class Result {
private:
    string accountName;
    string testTitle;
    int pointsEarned;
    int questionsCount;
    string logDate;

public:
    Result() : pointsEarned(0), questionsCount(0) {}

    string getUsername() const { return accountName; }
    void setUsername(const string& u) { accountName = u; }

    string getQuizTitle() const { return testTitle; }
    void setQuizTitle(const string& t) { testTitle = t; }

    int getScore() const { return pointsEarned; }
    void setScore(int s) { pointsEarned = s; }

    int getTotal() const { return questionsCount; }
    void setTotal(int t) { questionsCount = t; }

    string getDate() const { return logDate; }
    void setDate(const string& d) { logDate = d; }
};

class QuizDatabase {
public:
    static vector<Quiz> loadQuizzes() {
        vector<Quiz> list;
        string src = JsonParser::loadFileContents("quizzes.json");
        if (src.empty()) return list;

        size_t idx = 0; JsonParser::trimWhitespace(src, idx);
        if (idx >= src.size() || src[idx] != '[') return list;
        idx++;

        while (idx < src.size()) {
            JsonParser::trimWhitespace(src, idx);
            if (idx >= src.size() || src[idx] == ']') break;
            if (src[idx] != '{') { idx++; continue; }

            string objData = JsonParser::parseJsonObject(src, idx);
            string idVal = JsonParser::getValueByKey(objData, "id");
            string titleVal = JsonParser::getValueByKey(objData, "title");
            if (idVal.empty()) continue;

            Quiz q(JsonParser::safeStoi(idVal), titleVal);

            size_t qSection = objData.find("\"questions\"");
            if (qSection != string::npos) {
                size_t arrOpen = objData.find("[", qSection);
                if (arrOpen != string::npos) {
                    size_t subIdx = arrOpen + 1;
                    while (subIdx < objData.size()) {
                        JsonParser::trimWhitespace(objData, subIdx);
                        if (subIdx >= objData.size() || objData[subIdx] == ']') break;
                        if (objData[subIdx] != '{') { subIdx++; continue; }

                        string singleQ = JsonParser::parseJsonObject(objData, subIdx);
                        string qText = JsonParser::getValueByKey(singleQ, "text");
                        string cIndex = JsonParser::getValueByKey(singleQ, "correctIndex");

                        vector<string> options;
                        for (int o = 0; o < 4; o++) {
                            string optStr = JsonParser::getValueByKey(singleQ, "option" + to_string(o));
                            if (!optStr.empty()) options.push_back(optStr);
                        }

                        if (!qText.empty() && !cIndex.empty()) {
                            q.appendQuestion(Question(qText, options, JsonParser::safeStoi(cIndex)));
                        }

                        JsonParser::trimWhitespace(objData, subIdx);
                        if (subIdx < objData.size() && objData[subIdx] == ',') subIdx++;
                    }
                }
            }
            list.push_back(q);
            JsonParser::trimWhitespace(src, idx);
            if (idx < src.size() && src[idx] == ',') idx++;
        }
        return list;
    }

    static void saveQuizzes(const vector<Quiz>& list) {
        ostringstream oss;
        oss << "[\n";
        for (size_t i = 0; i < list.size(); i++) {
            oss << "  {\n";
            oss << "    \"id\": " << list[i].getId() << ",\n";
            oss << "    \"title\": " << JsonParser::wrapInQuotes(list[i].getTitle()) << ",\n";
            oss << "    \"questions\": [\n";
            auto qList = list[i].getQuestions();
            for (size_t j = 0; j < qList.size(); j++) {
                oss << "      {\n";
                oss << "        \"text\": " << JsonParser::wrapInQuotes(qList[j].getText()) << ",\n";
                oss << "        \"correctIndex\": " << qList[j].getCorrectIndex();

                auto optList = qList[j].getOptions();
                // Burada strukturu tam zəmanətli formaya saldıq: Vergüllər artıq qırılmayacaq
                for (size_t o = 0; o < optList.size(); o++) {
                    oss << ",\n        \"option" << o << "\": " << JsonParser::wrapInQuotes(optList[o]);
                }
                oss << "\n      }";
                if (j + 1 < qList.size()) oss << ",";
                oss << "\n";
            }
            oss << "    ]\n  }";
            if (i + 1 < list.size()) oss << ",";
            oss << "\n";
        }
        oss << "]\n";
        JsonParser::writeToFile("quizzes.json", oss.str());
    }

    static int generateNewId() {
        auto list = loadQuizzes();
        int maxVal = 0;
        for (const auto& q : list) {
            if (q.getId() > maxVal) maxVal = q.getId();
        }
        return maxVal + 1;
    }

    static vector<Result> loadResults() {
        vector<Result> records;
        string content = JsonParser::loadFileContents("results.json");
        if (content.empty()) return records;

        size_t idx = 0; JsonParser::trimWhitespace(content, idx);
        if (idx >= content.size() || content[idx] != '[') return records;
        idx++;

        while (idx < content.size()) {
            JsonParser::trimWhitespace(content, idx);
            if (idx >= content.size() || content[idx] == ']') break;
            if (content[idx] != '{') { idx++; continue; }

            string dataBlock = JsonParser::parseJsonObject(content, idx);
            Result entry;
            entry.setUsername(JsonParser::getValueByKey(dataBlock, "username"));
            entry.setQuizTitle(JsonParser::getValueByKey(dataBlock, "quizTitle"));

            string pt = JsonParser::getValueByKey(dataBlock, "score");
            string tt = JsonParser::getValueByKey(dataBlock, "total");
            if (!pt.empty()) entry.setScore(JsonParser::safeStoi(pt));
            if (!tt.empty()) entry.setTotal(JsonParser::safeStoi(tt));

            entry.setDate(JsonParser::getValueByKey(dataBlock, "date"));

            if (!entry.getUsername().empty()) records.push_back(entry);
            JsonParser::trimWhitespace(content, idx);
            if (idx < content.size() && content[idx] == ',') idx++;
        }
        return records;
    }

    static void appendResult(const Result& res) {
        auto allRes = loadResults();
        allRes.push_back(res);

        ostringstream oss;
        oss << "[\n";
        for (size_t i = 0; i < allRes.size(); i++) {
            oss << "  { \"username\": " << JsonParser::wrapInQuotes(allRes[i].getUsername())
                << ", \"quizTitle\": " << JsonParser::wrapInQuotes(allRes[i].getQuizTitle())
                << ", \"score\": " << allRes[i].getScore()
                << ", \"total\": " << allRes[i].getTotal()
                << ", \"date\": " << JsonParser::wrapInQuotes(allRes[i].getDate()) << " }";
            if (i + 1 < allRes.size()) oss << ",";
            oss << "\n";
        }
        oss << "]\n";
        JsonParser::writeToFile("results.json", oss.str());
    }
};