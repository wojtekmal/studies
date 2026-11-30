package nerwowiec;

import java.util.concurrent.Semaphore;

public class TopCard
{
    private final Semaphore semaphore;
    private int card;

    public TopCard(int card) {
        this.semaphore = new Semaphore(1);
        this.card = card;
    }

    public int get() throws InterruptedException
    {
        semaphore.acquire();
        int result = card;
        semaphore.release();
        return result;
    }

    public boolean put(int newCard, Long timeOfPut) throws InterruptedException
    {
        semaphore.acquire();

        boolean moveIsCorrect = GameRules.isInSequence(card, newCard);
        if (moveIsCorrect) card = newCard;

        timeOfPut = System.nanoTime();
        semaphore.release();
        return moveIsCorrect;
    }
}
