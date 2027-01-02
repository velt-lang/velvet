// cabins: signing in and joining. Both forms have no `onNext`: when it went well a whole new document comes, so nothing that the page held of a stranger, or of
// somebody else, is there for who is signed in now.

import type { Define } from "velvet/core";
import { useForm } from "velvet/rpc";
import { component } from "velvet/web";
import { Link } from "velvet/web/router";
import { joinRules, people, SHORTEST } from "../lines";
import { join, signIn } from "../routes";
import { Line } from "./line";
import { Shown } from "./picture";

/** A form beside a picture. */
const Beside = component<{ title: string } & Define.Slot<"default">>(
  ({ props, slots }) => () => (
    <main class="door wide">
      <figure>
        <Shown
          of={{
            file: "lodge-terrace",
            seen: "The lake seen past glowing windows from the shelter of the lodge terrace",
          }}
          sizes="(max-width: 60rem) 100vw, 50vw"
          first
        />
      </figure>
      <div>
        <h1>{props.title}</h1>
        {slots.default?.()}
      </div>
    </main>
  ),
);

export const SignIn = component<{}>((c) => {
  const signing = useForm(c, people.signIn, { first: { email: "", password: "" } });
  return () => (
    <Beside title="Come in">
      <p class="quiet">What you keep and book in this browser comes along.</p>
      <form class="steps" {...signing.form}>
        <Line of="email" label="Your e-mail address" says={signing.shown("email")}>
          <input
            type="email"
            {...signing.field("email")}
            autocomplete="username"
            aria-describedby="email-wrong"
          />
        </Line>
        <Line of="password" label="Your password" says={signing.shown("password")}>
          <input
            type="password"
            {...signing.field("password")}
            autocomplete="current-password"
            aria-describedby="password-wrong"
          />
        </Line>
        <p class="wrong" role="alert">
          {signing.error?.message ?? ""}
        </p>
        <button class="press" disabled={signing.pending}>
          Sign in
        </button>
      </form>
      <p>
        New here?{" "}
        <Link class="more" to={join.to()}>
          Join
        </Link>
      </p>
    </Beside>
  );
});

export const Join = component<{}>((c) => {
  const joining = useForm(c, people.join, {
    first: { name: "", email: "", password: "" },
    rules: joinRules,
  });
  return () => (
    <Beside title="Join us">
      <p class="quiet">
        So your trips and the cabins you keep are there in every browser of yours.
      </p>
      <form class="steps" {...joining.form}>
        <Line of="name" label="Your name" says={joining.shown("name")}>
          <input {...joining.field("name")} autocomplete="name" aria-describedby="name-wrong" />
        </Line>
        <Line of="email" label="Your e-mail address" says={joining.shown("email")}>
          <input
            type="email"
            {...joining.field("email")}
            autocomplete="username"
            aria-describedby="email-wrong"
          />
        </Line>
        <Line
          of="password"
          label={`A password, ${SHORTEST} letters or more`}
          says={joining.shown("password")}
        >
          <input
            type="password"
            {...joining.field("password")}
            autocomplete="new-password"
            aria-describedby="password-wrong"
          />
        </Line>
        <p class="wrong" role="alert">
          {joining.error?.message ?? ""}
        </p>
        <button class="press" disabled={joining.pending}>
          Join
        </button>
      </form>
      <p>
        Here before?{" "}
        <Link class="more" to={signIn.to()}>
          Sign in
        </Link>
      </p>
    </Beside>
  );
});
