#pragma once

#include <algorithm>
#include <cstddef>
#include <memory>
#include <utility>
#include <vector>

// Szablon klasy: przechowuje obiekty dowolnego typu T, np. Repository<Customer>, i jest ich właścicielem.
// Kompilator tworzy osobną klasę dla każdego T, dlatego cały kod szablonu jest w pliku .h.
// Repozytorium nie da się skopiować, bo unique_ptr nie pozwala się kopiować.
template <typename T>
class Repository {
public:
    using Pointer = std::unique_ptr<T>;  // using: krótsza nazwa typu

    // Przejmuje obiekt na własność i zwraca referencję do niego.
    T& add(Pointer item) {
        items.push_back(std::move(item));  // std::move: własność przechodzi do wektora
        return *items.back();
    }

    // Usuwa obiekt (i zwalnia jego pamięć). Szuka go po adresie.
    void remove(const T& item) {
        // typename mówi kompilatorowi, że to, co stoi dalej, jest nazwą typu.
        typename std::vector<Pointer>::iterator found = std::find_if(
            items.begin(), items.end(), [&item](const Pointer& p) { return p.get() == &item; });
        if (found != items.end()) {  // wynik find_if trzeba porównać z end(): end() znaczy "nie znaleziono"
            items.erase(found);
        }
    }

    // Zwykłe wskaźniki: można z nich korzystać, ale obiekty dalej należą do repozytorium.
    std::vector<T*> getAll() const {
        std::vector<T*> result;
        for (const Pointer& item : items) {
            result.push_back(item.get());
        }
        return result;
    }

    // Szablon metody: condition to dowolna lambda, która dla obiektu zwraca true albo false.
    template <typename Condition>
    std::vector<T*> find(Condition condition) const {
        std::vector<T*> result;
        for (const Pointer& item : items) {
            if (condition(*item)) {
                result.push_back(item.get());
            }
        }
        return result;
    }

    // Pierwszy obiekt spełniający warunek albo nullptr, gdy takiego nie ma.
    template <typename Condition>
    T* findFirst(Condition condition) const {
        auto found = std::find_if(items.begin(), items.end(),
                                  [&condition](const Pointer& p) { return condition(*p); });
        if (found == items.end()) {
            return nullptr;
        }
        return found->get();
    }

    std::size_t size() const { return items.size(); }

private:
    std::vector<Pointer> items;
};
