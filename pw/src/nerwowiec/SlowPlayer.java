package nerwowiec;

public final class SlowPlayer implements Player {
    @Override
    public Move chooseMove(int[] hand, int[] topCards) throws InterruptedException {
        for (int s = 0; s < topCards.length; s++) {
            Thread.sleep(100);
            for (int h = 0; h < hand.length; h++) {
                if (GameRules.isInSequence(hand[h], topCards[s])) {
                    return new Move.PlayCard(h, s);
                }
            }
        }
        return Move.WAIT;
    }
}