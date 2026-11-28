package nerwowiec;

import java.util.Iterator;
import java.util.List;
import java.util.concurrent.CountDownLatch;
import java.util.concurrent.atomic.AtomicInteger;
import java.util.function.IntBinaryOperator;

public class BotContainer implements Runnable
{
    private final int id;
    private final List<Integer> hand;
    private final Iterator<Integer> stack;
    private final AtomicInteger[] uncovered;
    private final Player player;
    private final List<RecordedMove> records;
    private final CountDownLatch latch;

    public BotContainer(int id, List<Integer> hand, Iterator<Integer> stack,
                        AtomicInteger[] uncovered, Player player,
                        List<RecordedMove> records, CountDownLatch latch) {
        this.id = id;
        this.hand = hand;
        this.stack = stack;
        this.uncovered = uncovered;
        this.player = player;
        this.records = records;
        this.latch = latch;
    }

    private static int[] asArray(List<Integer> integers) {
        return integers.stream().mapToInt(i -> i).toArray();
    }

    private static class ConditionalUpdater implements IntBinaryOperator {

        @Override
        public int applyAsInt(int prevCard, int newCard) {
            return GameRules.isInSequence(prevCard, newCard) ? newCard : prevCard;
        }
    }

    private void handleMove(Player.Move.PlayCard move) {
        System.out.println("handling move");
        if (move.cardIndex() < 0 || move.cardIndex() >= hand.size()) {
            System.err.printf("[%d] illegal move: card index out of range%n", id);
            return;
        }
        if (move.stackIndex() < 0 || move.stackIndex() >= uncovered.length) {
            System.err.printf("[%d] illegal move: stack index out of range%n", id);
            return;
        }

        int cardToPlace = hand.get(move.cardIndex());
        int cardIndex = move.cardIndex();
        int stackIndex = move.stackIndex();

        int newTopCard = uncovered[stackIndex].accumulateAndGet(
                cardToPlace,
                new ConditionalUpdater()
        );

        if (newTopCard != cardToPlace) return;

        if (stack.hasNext()) hand.set(cardIndex, stack.next());
        else hand.remove(cardIndex);

        records.add(new RecordedMove(Clock.nanoTime(), id, stackIndex, cardToPlace));
    }

    @Override
    public void run() {
        try
        {
            while (true)
            {
                int nPlayers = uncovered.length;
                int[] uncoveredSnapshot = new int[nPlayers];

                for (int i = 0; i < nPlayers; i++) {
                    uncoveredSnapshot[i] = uncovered[i].get();
                }

                Player.Move chosenMove =
                        player.chooseMove(asArray(hand), uncoveredSnapshot);
                if (Thread.interrupted()) throw new InterruptedException();

                if (chosenMove == Player.Move.WAIT) continue;

                handleMove((Player.Move.PlayCard) chosenMove);

                if (hand.isEmpty()) {
                    latch.countDown();
                    break;
                }
            }
        }
        catch (InterruptedException ignored) {}
    }
}
