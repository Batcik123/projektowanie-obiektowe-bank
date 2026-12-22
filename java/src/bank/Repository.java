package bank;

import java.util.ArrayList;
import java.util.Iterator;
import java.util.List;
import java.util.function.Predicate;

/** Klasa generyczna: przechowuje obiekty jednego typu T, np. Repository<Customer> trzyma klientów. */
public class Repository<T> implements Iterable<T> {
    private final List<T> items = new ArrayList<>();

    public void add(T item) {
        items.add(item);
    }

    public void remove(T item) {
        items.remove(item);
    }

    /** Kopia tylko do odczytu, żeby nikt z zewnątrz nie zmienił zawartości. */
    public List<T> getAll() {
        return List.copyOf(items);
    }

    /** Zwraca obiekty, które spełniają warunek podany jako lambda. */
    public List<T> find(Predicate<T> condition) {
        List<T> found = new ArrayList<>();
        for (T item : items) {
            if (condition.test(item)) {
                found.add(item);
            }
        }
        return found;
    }

    public int size() {
        return items.size();
    }

    /** Dzięki tej metodzie można pisać "for (T item : repository)". Pętla idzie po kopii listy. */
    @Override
    public Iterator<T> iterator() {
        return getAll().iterator();
    }
}
