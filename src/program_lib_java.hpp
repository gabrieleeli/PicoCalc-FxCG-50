#pragma once
// Servizi comuni della libreria di Java (v1.21.0): testo, toString(),
// hashCode(), equals(), compareTo() e Comparator con le regole di Java,
// chiamata delle funzioni (lambda, riferimenti a metodi, combinatori),
// identita' dei wrapper, nomi delle classi, java.util.Formatter.
// Usato da program_lib_java.cpp, program_lib_java_util.cpp, program_format.cpp.
#include "program_lib.hpp"
#include <initializer_list>
#include <string>

namespace fx::prog::jv {

[[noreturn]] void raise(Vm& vm, const char* cls, const std::string& msg);
[[noreturn]] void npe(Vm& vm, const std::string& msg);
std::u16string text(Vm& vm, const Value& v);                  // testo di una String (NullPointerException se null)
Value jstr(Vm& vm, std::u16string_view s);
Value jstr8(Vm& vm, const std::string& s);
std::string toStr(Vm& vm, const Value& v);                      // String.valueOf(v)
std::u16string toStr16(Vm& vm, const Value& v);
std::int32_t hash(Vm& vm, const Value& v);                      // v.hashCode() (0 per null)
bool equals(Vm& vm, const Value& a, const Value& b);            // Objects.equals(a, b)
int compare(Vm& vm, const Value& a, const Value& b, const Value* cmp);   // cmp.compare(a, b) o a.compareTo(b)
Value call(Vm& vm, const Value& fn, std::initializer_list<Value> args);  // funzione (chiusura o combinatore)
Value box(Vm& vm, Value v);                                     // Integer.valueOf: identita' (0 nella cache)
std::string className(Vm& vm, const Value& v);                  // getClass().getName()
std::string simpleName(Vm& vm, const Value& v);                 // getClass().getSimpleName()
std::string javaName(const ClassInfo* c);                       // nome binario: pkg.Esterna$Interna
std::string identityHex(const Value& v);                        // esadecimale di System.identityHashCode
std::int32_t identityHash(const Value& v);
std::string realToString(double d, bool isFloat);               // Double.toString / Float.toString
std::string format(Vm& vm, const std::u16string& fmt, const Value* args, int argc);   // String.format
std::string formatRef(Vm& vm, const Value& v);                  // toString() di un oggetto (collezioni, array, oggetti)
bool isJavaList(const Obj* o);
bool isJavaMapObj(const Obj* o);
std::u16string upper(const std::u16string& s);
std::u16string lower(const std::u16string& s);
bool isLetter(char16_t c);
bool isDigit(char16_t c);
bool isWhitespace(char16_t c);
bool isUpper(char16_t c);
bool isLower(char16_t c);
char16_t toUpperC(char16_t c);
char16_t toLowerC(char16_t c);

} // namespace fx::prog::jv

namespace fx::prog {
// program_lib_java_util.cpp: collezioni (ordine d'iterazione delle mappe di Java,
// viste keySet/values/entrySet, voci), StringJoiner, Math.random
std::vector<std::uint32_t> javaMapOrder(Vm& vm, MapObj* m);
std::int32_t javaMapFind(Vm& vm, MapObj* m, const Value& key);
Value javaEntryKey(Vm& vm, NativeObj* entry);
Value javaEntryValue(Vm& vm, NativeObj* entry);
std::string javaViewToString(Vm& vm, NativeObj* view);
std::string javaJoinerText(Vm& vm, NativeObj* joiner);
std::vector<Value> javaElements(Vm& vm, const Value& iterable);   // elementi di una collezione, vista o array
double javaMathRandom(Vm& vm);
const NativeEntry* libJavaLangEntries(std::size_t& n);
std::string javaTraceText(Vm& vm, const Value& ex);             // printStackTrace() senza la stampa
} // namespace fx::prog
