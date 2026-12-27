#include <jni.h>
#include <algorithm>
#include <exception>
#include <sstream>
#include <string>
#include "xiangqi_core.hpp"
#include "search.hpp"

namespace {
std::string jsonEscape(const std::string& value) {
    std::ostringstream out;
    for (unsigned char c : value) {
        switch (c) {
            case '"': out << "\\\""; break;
            case '\\': out << "\\\\"; break;
            case '\n': out << "\\n"; break;
            case '\r': out << "\\r"; break;
            case '\t': out << "\\t"; break;
            default:
                if (c < 0x20) {
                    const char hex[] = "0123456789abcdef";
                    out << "\\u00" << hex[c >> 4] << hex[c & 0x0f];
                } else out << static_cast<char>(c);
        }
    }
    return out.str();
}
}

extern "C" JNIEXPORT jstring JNICALL
Java_com_jjxiangqi_app_NativeEngine_analyzeFen(JNIEnv* env, jobject,
                                                jstring fenText, jint depth, jint timeMs) {
    if (fenText == nullptr) return env->NewStringUTF("{\"ok\":false,\"error\":\"FEN is null\"}");
    const char* raw = env->GetStringUTFChars(fenText, nullptr);
    if (raw == nullptr) return nullptr;
    const std::string fen(raw);
    env->ReleaseStringUTFChars(fenText, raw);

    try {
        xq::ParseError parseError;
        auto position = xq::parseFen(fen, &parseError);
        if (!position) {
            const std::string response = "{\"ok\":false,\"error\":\"" + jsonEscape(parseError.message) + "\"}";
            return env->NewStringUTF(response.c_str());
        }
        xq::SearchLimits limits;
        limits.maxDepth = std::clamp(static_cast<int>(depth), 1, 20);
        limits.timeMs = std::clamp(static_cast<int>(timeMs), 50, 30000);
        limits.maxNodes = 2000000;
        xq::Searcher searcher;
        const auto result = searcher.search(*position, limits);
        std::ostringstream out;
        out << "{\"ok\":true,\"bestMove\":";
        if (result.bestMove) out << "\"" << xq::toUcci(*result.bestMove) << "\"";
        else out << "null";
        out << ",\"score\":" << result.score
            << ",\"completedDepth\":" << result.completedDepth
            << ",\"nodes\":" << result.nodes
            << ",\"timedOut\":" << (result.timedOut ? "true" : "false")
            << ",\"pv\":[";
        for (size_t i = 0; i < result.principalVariation.size(); ++i) {
            if (i) out << ',';
            out << '"' << xq::toUcci(result.principalVariation[i]) << '"';
        }
        out << "]}";
        const std::string response = out.str();
        return env->NewStringUTF(response.c_str());
    } catch (const std::exception& e) {
        const std::string response = "{\"ok\":false,\"error\":\"" + jsonEscape(e.what()) + "\"}";
        return env->NewStringUTF(response.c_str());
    } catch (...) {
        return env->NewStringUTF("{\"ok\":false,\"error\":\"unknown native error\"}");
    }
}


extern "C" JNIEXPORT jstring JNICALL
Java_com_jjxiangqi_app_NativeEngine_legalMovesFen(JNIEnv* env, jobject, jstring fenText) {
    if (fenText == nullptr) return env->NewStringUTF("ERR|FEN is null");
    const char* raw = env->GetStringUTFChars(fenText, nullptr);
    if (raw == nullptr) return nullptr;
    const std::string fen(raw);
    env->ReleaseStringUTFChars(fenText, raw);
    xq::ParseError error;
    auto position = xq::parseFen(fen, &error);
    if (!position) return env->NewStringUTF(("ERR|" + jsonEscape(error.message)).c_str());
    const auto moves = xq::generateLegalMoves(*position);
    std::ostringstream out;
    for (size_t i = 0; i < moves.size(); ++i) {
        if (i) out << ',';
        out << xq::toUcci(moves[i]);
    }
    return env->NewStringUTF(out.str().c_str());
}

extern "C" JNIEXPORT jstring JNICALL
Java_com_jjxiangqi_app_NativeEngine_applyMoveFen(JNIEnv* env, jobject, jstring fenText, jstring moveText) {
    if (fenText == nullptr || moveText == nullptr) return env->NewStringUTF("ERR|FEN or move is null");
    const char* fenRaw = env->GetStringUTFChars(fenText, nullptr);
    if (fenRaw == nullptr) return nullptr;
    const std::string fen(fenRaw);
    env->ReleaseStringUTFChars(fenText, fenRaw);
    const char* moveRaw = env->GetStringUTFChars(moveText, nullptr);
    if (moveRaw == nullptr) return nullptr;
    const std::string moveTextValue(moveRaw);
    env->ReleaseStringUTFChars(moveText, moveRaw);
    xq::ParseError error;
    auto position = xq::parseFen(fen, &error);
    if (!position) return env->NewStringUTF(("ERR|" + jsonEscape(error.message)).c_str());
    auto move = xq::parseUcci(moveTextValue);
    if (!move || !xq::makeMove(*position, *move))
        return env->NewStringUTF("ERR|非法着法或当前局面不允许此移动");
    const std::string response = "OK|" + xq::exportFen(*position);
    return env->NewStringUTF(response.c_str());
}


extern "C" JNIEXPORT jstring JNICALL
Java_com_jjxiangqi_app_NativeEngine_statusFen(JNIEnv* env, jobject, jstring fenText) {
    if (fenText == nullptr) return env->NewStringUTF("ERR|FEN is null");
    const char* raw = env->GetStringUTFChars(fenText, nullptr);
    if (raw == nullptr) return nullptr;
    const std::string fen(raw);
    env->ReleaseStringUTFChars(fenText, raw);
    xq::ParseError error;
    auto position = xq::parseFen(fen, &error);
    if (!position) return env->NewStringUTF(("ERR|" + jsonEscape(error.message)).c_str());
    const auto moves = xq::generateLegalMoves(*position);
    const char* status = moves.empty() ? (xq::isInCheck(*position, position->sideToMove) ? "CHECKMATE" : "STALEMATE")
                                      : (xq::isInCheck(*position, position->sideToMove) ? "CHECK" : "NORMAL");
    return env->NewStringUTF(status);
}


extern "C" JNIEXPORT jstring JNICALL
Java_com_jjxiangqi_app_NativeEngine_bestMoveFen(JNIEnv* env, jobject, jstring fenText, jint depth, jint timeMs) {
    if (fenText == nullptr) return env->NewStringUTF("ERR|FEN is null");
    const char* raw = env->GetStringUTFChars(fenText, nullptr);
    if (raw == nullptr) return nullptr;
    const std::string fen(raw);
    env->ReleaseStringUTFChars(fenText, raw);
    try {
        xq::ParseError error;
        auto position = xq::parseFen(fen, &error);
        if (!position) return env->NewStringUTF(("ERR|" + jsonEscape(error.message)).c_str());
        xq::SearchLimits limits;
        limits.maxDepth = std::clamp(static_cast<int>(depth), 1, 16);
        limits.timeMs = std::clamp(static_cast<int>(timeMs), 50, 15000);
        limits.maxNodes = 1000000;
        xq::Searcher searcher;
        const auto result = searcher.search(*position, limits);
        if (!result.bestMove) return env->NewStringUTF("NONE");
        const std::string move = xq::toUcci(*result.bestMove);
        return env->NewStringUTF(move.c_str());
    } catch (const std::exception& e) {
        return env->NewStringUTF(("ERR|" + jsonEscape(e.what())).c_str());
    } catch (...) {
        return env->NewStringUTF("ERR|unknown native error");
    }
}
