package nerwowiec;

import lab03.examples.CountDown;

import java.time.Duration;
import java.time.temporal.ChronoUnit;
import java.util.*;
import java.util.concurrent.ConcurrentHashMap;
import java.util.concurrent.CountDownLatch;
import java.util.concurrent.Semaphore;
import java.util.concurrent.TimeUnit;
import java.util.concurrent.atomic.AtomicInteger;

public class ParallelEngine implements Engine {
    @Override
    public List<RecordedMove> playGame(List<Player> players, List<Iterator<Integer>> stacks, Duration timeout) throws InterruptedException {
        int nPlayers = players.size();
        AtomicInteger[] uncovered = new AtomicInteger[nPlayers];

        // Dane o rozgrywkach pojedynczych graczy są zbierane osobno. Potem
        // będą łączone. Trzeba pilnować, żeby zbieranie danych było robione
        // tak, żeby albo nie wstawiało nowy zapis, albo wstawiało pełny.
        List<List<RecordedMove>> recordLists = new ArrayList<>();

        CountDownLatch latch = new CountDownLatch(nPlayers - 1);

        Thread[] threads = new Thread[nPlayers];

        for (int i = 0; i < nPlayers; i++) {
            List<RecordedMove> records = new ArrayList<>();
            recordLists.add(records);

            Player player = players.get(i);
            Iterator<Integer> stack = stacks.get(i);

            // Zakładamy, że każdy stos ma przynajmniej 5 kart.
            List<Integer> hand = new ArrayList<>();
            for (int j = 0; j < GameRules.HAND_SIZE; j++) hand.add(stack.next());
            uncovered[i] = new AtomicInteger(stack.next());

            threads[i] = new Thread(new BotContainer(
                    i, hand, stack, uncovered, player, records, latch));
        }

        for (int i = 0; i < nPlayers; i++) {
            threads[i].start();
        }

        //boolean gameFinished = latch.await(timeout.toNanos(), TimeUnit.NANOSECONDS);
        latch.await();

        for (int i = 0; i < nPlayers; i++) {
            threads[i].interrupt();
        }

        List<RecordedMove> result = new ArrayList<>();

        for (List<RecordedMove> records : recordLists) {
            result.addAll(records);
        }

        // Idea mi podpowiedziało, że można tak zwięźle posortować.
        result.sort(Comparator.comparing(RecordedMove::nanos));

        return result;
    }
}
