#pragma once

#include <algorithm>
#include <cstddef>
#include <memory>
#include <utility>
#include <vector>

// Przechowuje obiekty jednego, dowolnego typu T, np. Repository<Customer>, i jest ich właścicielem.
// Szablon klasy: kompilator tworzy osobną klasę dla każdego T, więc cały kod musi być w nagłówku.
template <typename T>
class Repository {
public:
    using Pointer = std::unique_ptr<T>;  // using: alias typu wskaźnika-właściciela

    Repository() = default;
    // Repozytorium jest jedynym właścicielem obiektów, więc nie można go kopiować
    // (dwie kopie usuwałyby te same obiekty). Można je przenieść: własność przechodzi dalej.
    Repository(const Repository&) = delete;
    Repository& operator=(const Repository&) = delete;
    Repository(Repository&&) noexcept = default;
    Repository& operator=(Repository&&) noexcept = default;

    // Przejmuje obiekt na własność i zwraca referencję do niego.
    T& add(Pointer item) {
        items.push_back(std::move(item));
        return *items.back();
    }

    // Usuwa obiekt (i zwalnia jego pamięć). Szuka go po adresie.
    void remove(const T& item) {
        typename std::vector<Pointer>::iterator found = std::find_if(
            items.begin(), items.end(), [&item](const Pointer& p) { return p.get() == &item; });
        if (found != items.end()) {
            items.erase(found);
        }
    }

    // Wskaźniki bez własności: można z nich korzystać, ale nie wolno ich usuwać.
    std::vector<T*> getAll() const {
        std::vector<T*> result;
        for (const Pointer& item : items) {
            result.push_back(item.get());
        }
        return result;
    }

    // Szablon funkcji: Condition to dowolna funkcja lub lambda T& -> bool.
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

    // Pierwszy obiekt spełniający warunek albo nullptr.
    template <typename Condition>
    T* findFirst(Condition condition) const {
        auto found = std::find_if(items.begin(), items.end(),
                                  [&condition](const Pointer& p) { return condition(*p); });
        return found == items.end() ? nullptr : found->get();
    }

    std::size_t size() const { return items.size(); }

private:
    std::vector<Pointer> items;
};
