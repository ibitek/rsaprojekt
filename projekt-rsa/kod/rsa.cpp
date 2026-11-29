#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#ifdef _WIN32
#include <windows.h>
#endif

using namespace std;

const int MODUL = 3233;
const int PUBLICZNY = 7;
const int PRYWATNY = 1783;
const int LIMIT_TEKSTU = 10000;
const int LIMIT_SZYFRU = LIMIT_TEKSTU * 5; // Cztery cyfry i spacja na bajt.

int liczba(const char* pytanie, int minimum, int maksimum)
{
    cout << pytanie;
    string tekst;
    if (!getline(cin, tekst) || tekst.size() > 31)
        return -1;

    istringstream wejscie(tekst);
    int wartosc;
    if (!(wejscie >> wartosc) || !wejscie.eof() || wartosc < minimum || wartosc > maksimum)
        return -1;
    return wartosc;
}

// Po każdym mnożeniu bierzemy resztę, żeby liczby pozostały małe.
int RSA(int podstawa, int wykladnik)
{
    int wynik = 1;
    for (; wykladnik > 0; wykladnik /= 2) {
        if (wykladnik % 2 == 1)
            wynik = wynik * podstawa % MODUL;
        podstawa = podstawa * podstawa % MODUL;
    }
    return wynik;
}

string nazwaPliku(const char* pytanie, const char* domyslna)
{
    cout << pytanie << " [Enter = " << domyslna << "]: ";
    string nazwa;
    getline(cin, nazwa);
    return nazwa.empty() ? domyslna : nazwa;
}

string pobierzDane(bool szyfrowanie)
{
    const int limit = szyfrowanie ? LIMIT_TEKSTU : LIMIT_SZYFRU;
    int zrodlo = liczba("Dane: 1 - klawiatura, 2 - plik: ", 1, 2);
    if (zrodlo == 1) {
        cout << "Wpisz dane w jednym wierszu: ";
        string dane;
        if (getline(cin, dane) && dane.size() <= static_cast<size_t>(limit))
            return dane;
        return {};
    }
    if (zrodlo != 2)
        return {};

    string nazwa = nazwaPliku("Nazwa pliku", szyfrowanie ? "dane.txt" : "wynik.txt");
    if (!cin || nazwa.size() > 255)
        return {};

    // Tryb binarny zachowuje wszystkie bajty, w tym końce wierszy.
    ifstream plik(nazwa, ios::binary);
    if (!plik) {
        cout << "Nie mozna otworzyc wskazanego pliku.\n";
        return {};
    }
    string dane(limit + 1, '\0');
    plik.read(&dane[0], dane.size());
    if (plik.bad() || plik.gcount() > limit)
        return {};
    dane.resize(plik.gcount());
    return dane;
}

string szyfruj(const string& dane)
{
    string wynik;
    for (unsigned char bajt : dane)
        wynik += to_string(RSA(bajt, PUBLICZNY)) + ' ';
    return wynik;
}

string odszyfruj(const string& dane)
{
    istringstream szyfr(dane);
    string liczba, wynik;
    // Szyfrogram zawiera liczby dziesiętne oddzielone białymi znakami.
    while (szyfr >> liczba) {
        int blok = 0;
        for (char cyfra : liczba) {
            if (cyfra < '0' || cyfra > '9')
                return {};
            blok = blok * 10 + (cyfra - '0');
            if (blok >= MODUL)
                return {};
        }
        int bajt = RSA(blok, PRYWATNY);
        if (bajt > 255)
            return {};
        wynik += static_cast<char>(bajt);
    }
    return wynik;
}

void zapisz(const string& wynik, bool szyfrowanie)
{
    string nazwa = nazwaPliku("Plik wynikowy", szyfrowanie ? "wynik.txt" : "odszyfrowane.txt");
    if (nazwa.size() > 255) {
        cout << "Zbyt dluga nazwa.\n";
        return;
    }

    if (ifstream(nazwa, ios::binary) &&
        liczba("Plik istnieje. Nadpisac? 1 - tak, 0 - nie: ", 0, 1) != 1) {
        cout << "Anulowano zapis.\n";
        return;
    }
    ofstream plik(nazwa, ios::binary);
    if (!plik) {
        cout << "Nie mozna utworzyc pliku.\n";
        return;
    }
    plik << wynik;
    plik.close();
    if (plik)
        cout << "Zapisano: " << nazwa << '\n';
    else
        cout << "Blad zapisu pliku.\n";
}

int main()
{
#ifdef _WIN32
    SetConsoleCP(CP_UTF8);
    SetConsoleOutputCP(CP_UTF8);

    // Ścieżki względne zaczynają się w folderze programu.
    wchar_t bufor[32768];
    unsigned dlugosc = GetModuleFileNameW(nullptr, bufor, 32768);
    if (dlugosc > 0 && dlugosc < 32768) {
        wstring sciezka(bufor, dlugosc);
        size_t separator = sciezka.find_last_of(L'\\');
        if (separator != wstring::npos) {
            sciezka.resize(separator + 1);
            SetCurrentDirectoryW(sciezka.c_str());
        }
    }
#endif

    cout << "RSA - szyfrowanie wiadomosci\n";
    cout << "Program korzysta z gotowej, szkolnej pary kluczy RSA.\n";
    while (true) {
        int opcja = liczba("\n1 - szyfruj\n2 - odszyfruj\n3 - pokaz klucze\n0 - koniec\nWybor: ", 0, 3);
        if (opcja == 0 || !cin)
            break;
        if (opcja < 0) {
            cout << "Wybierz opcje 0-3.\n";
            continue;
        }
        if (opcja == 3) {
            cout << "Publiczny (n, e): " << MODUL << ' ' << PUBLICZNY << '\n';
            cout << "Prywatny (n, d): " << MODUL << ' ' << PRYWATNY << '\n';
            continue;
        }

        bool szyfrowanie = opcja == 1;
        string dane = pobierzDane(szyfrowanie);
        if (dane.empty()) {
            cout << "Sprawdz zrodlo, zawartosc i rozmiar danych.\n";
            continue;
        }

        string wynik = szyfrowanie ? szyfruj(dane) : odszyfruj(dane);
        if (wynik.empty()) {
            cout << "Bledny szyfrogram.\n";
            continue;
        }
        zapisz(wynik, szyfrowanie);
    }
}

// Biblioteki i pochodzenie kodu
// fstream, iostream, sstream i string: biblioteka standardowa C++.
// windows.h: API Microsoft Windows, używane tylko przy kompilacji dla Windowsa.
// EXE zbudowano przez Zig 0.15.2 z LLVM libc++ (Apache-2.0 z LLVM Exceptions)
// oraz składnikami runtime MinGW-w64. Informacje licencyjne są w folderze licencje.
// Wzorem funkcji RSA był RSAszyfrtekst.cpp omawiany na lekcji.
