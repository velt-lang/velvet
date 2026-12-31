// Common app: a component that uses itself: comments, their answers and the answers to those. One comes in between two others.

import { component } from "velvet";
import { say } from "./said";

type Comment = { id: number; text: string; answers: Comment[] };

const first: Comment = {
  id: 1,
  text: "One core",
  answers: [
    { id: 2, text: "Why?", answers: [{ id: 3, text: "Less code", answers: [] }, { id: 4, text: "One way", answers: [] }] },
    { id: 5, text: "Yes", answers: [] },
  ],
};

/** The same comments with one answer more. What isn't on the way to it stays the same object. */
const answered = (all: Comment[], id: number, answer: Comment): Comment[] =>
  all.map((x) => {
    if (x.id === id) {
      return { id, text: x.text, answers: [...x.answers.slice(0, 1), answer, ...x.answers.slice(1)] };
    }
    const answers = answered(x.answers, id, answer);
    return answers.some((y, i) => y !== x.answers[i]) ? { id: x.id, text: x.text, answers } : x;
  });

const Thread = component<{ comment: Comment; depth?: number; onAnswer: (id: number) => void }>(({ props, signal, onUnmounted }) => {
  const likes = signal(0);
  onUnmounted(() => say(`comment ${props.comment.id} gone`));
  return () => {
    const { comment, depth = 1 } = props;
    say(`comment ${comment.id}`);
    return (
      <li id={`comment-${comment.id}`}>
        {depth}. {comment.text}: {likes.value}
        <button id={`like-${comment.id}`} onClick={() => { likes.value += 1; }}>Like</button>
        <button id={`answer-${comment.id}`} onClick={() => props.onAnswer(comment.id)}>Answer</button>
        {comment.answers.length > 0 && <ul>{comment.answers.map((x) => <Thread key={x.id} comment={x} depth={depth + 1} onAnswer={props.onAnswer} />)}</ul>}
      </li>
    );
  };
});

export const App = component(({ signal }) => {
  const all = signal<Comment[]>([first]);
  const next = signal(6);
  const answer = (id: number) => {
    all.value = answered(all.value, id, { id: next.value, text: `New ${next.value}`, answers: [] });
    next.value += 1;
  };
  return () => (
    <main>
      <ul id="all">
        {all.value.map((x) => <Thread key={x.id} comment={x} onAnswer={answer} />)}
      </ul>
      <button id="none" onClick={() => { all.value = [{ id: 1, text: "One core", answers: [] }]; }}>None</button>
    </main>
  );
});
