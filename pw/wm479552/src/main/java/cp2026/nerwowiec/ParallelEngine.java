package cp2026.nerwowiec;

import java.time.Duration;
import java.util.ArrayList;
import java.util.Comparator;
import java.util.Iterator;
import java.util.List;
import java.util.concurrent.CountDownLatch;
import java.util.concurrent.TimeUnit;

public class ParallelEngine implements Engine {
    @Override
    public List<RecordedMove> playGame(List<Player> players, List<Iterator<Integer>> stacks, Duration timeout) throws InterruptedException {
        int nPlayers = players.size();
        TopCard[] topCards = new TopCard[nPlayers];

        // The records are collected separately for each player and after the
        // game ends they are concatenated and sorted.
        List<List<RecordedMove>> recordLists = new ArrayList<>();

        CountDownLatch latch = new CountDownLatch(nPlayers - 1);

        Thread[] threads = new Thread[nPlayers];

        for (int i = 0; i < nPlayers; i++) {
            List<RecordedMove> records = new ArrayList<>();
            recordLists.add(records);

            Player player = players.get(i);
            Iterator<Integer> stack = stacks.get(i);

            // We assume that each stack has at least 5 cards.
            List<Integer> hand = new ArrayList<>();
            for (int j = 0; j < GameRules.HAND_SIZE; j++) hand.add(stack.next());
            topCards[i] = new TopCard(stack.next());

            threads[i] = new Thread(new BotContainer(
                    i, hand, stack, topCards, player, records, latch));
        }

        for (int i = 0; i < nPlayers; i++) {
            threads[i].start();
        }

        boolean gameFinished = false;

        try {
            // We have to be ready for the main thread to be interrupted,
            // because otherwise the BotContainers won't be interrupted
            // immediately afterward (because playGame will finish). We can
            // ignore the interrupt to the playGame thread because we clean
            // up right after this try-catch block.
            gameFinished = latch.await(
                    timeout.toNanos(), TimeUnit.NANOSECONDS);
        } catch (InterruptedException ignored) {}

        for (int i = 0; i < nPlayers; i++) {
            threads[i].interrupt();
        }

        List<RecordedMove> result = new ArrayList<>();

        for (List<RecordedMove> records : recordLists) {
            result.addAll(records);
        }

        // Idea told me that sorting over a field of a record can be done so
        // succinctly.
        result.sort(Comparator.comparing(RecordedMove::nanos));

        System.out.println("Game finished because " +
                (gameFinished ? "the players finished their cards." :
                        "the time has passed or the main thread has been interrupted."));

        return result;
    }
}
