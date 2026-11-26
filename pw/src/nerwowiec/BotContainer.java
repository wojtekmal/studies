package nerwowiec;

import java.util.ArrayList;
import java.util.Arrays;
import java.util.Iterator;
import java.util.List;
import java.util.concurrent.CountDownLatch;
import java.util.concurrent.Semaphore;
import java.util.concurrent.atomic.AtomicInteger;
import java.util.function.IntBinaryOperator;

public class BotContainer implements Runnable
{
    private int id;
    private int[] hand;
    private Iterator<Integer> stack;
    private AtomicInteger[] uncovered;
    private Player player;
    private List<RecordedMove> records;
    private CountDownLatch latch;

    public BotContainer(int id, int[] hand, Iterator<Integer> stack,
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

    private static class ConditionalUpdator implements IntBinaryOperator {

        @Override
        public int applyAsInt(int prevCard, int newCard) {
            int diffMod = (prevCard - newCard + 13) % 13;
            return diffMod == 1 || diffMod == 12 ? newCard : prevCard;
        }
    }

    private void handleMove(Player.Move.PlayCard move) {
        int cardToPlace = hand[move.cardIndex()];
        int cardIndex = move.cardIndex();
        int stackIndex = move.stackIndex();

        int newTopCard = uncovered[stackIndex].accumulateAndGet(
                cardToPlace,
                new ConditionalUpdator()
        );

        if (newTopCard != cardToPlace) return;

        if (stack.hasNext()) {
            hand[cardIndex] = stack.next();
        }
        else {
            hand[cardIndex] = hand[hand.length - 1];
            hand = Arrays.copyOfRange(hand, 0, hand.length - 1);
        }

        records.add(new RecordedMove(Clock.nanoTime(), id,
                stackIndex, cardIndex));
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

                Player.Move chosenMove = player.chooseMove(hand, uncoveredSnapshot);
                if (Thread.interrupted()) throw new InterruptedException();

                if (chosenMove == Player.Move.WAIT) continue;

                handleMove((Player.Move.PlayCard) chosenMove);

                if (hand.length == 0) {
                    latch.countDown();
                    break;
                }
            }
        }
        catch (InterruptedException ignored) {}
    }
}
