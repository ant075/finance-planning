CREATE TABLE IF NOT EXISTS expenses (
    id bigserial PRIMARY KEY,
    name text NOT NULL CHECK (btrim(name) <> ''),
    amount numeric(19, 2) NOT NULL CHECK (amount >= 0 AND amount <= 92233720368547758.07),
    period smallint NOT NULL CHECK (period IN (0, 1, 2, 3, 4, 5, 6)),
    is_active boolean NOT NULL DEFAULT TRUE,
    created_at timestamptz NOT NULL DEFAULT now(),
    updated_at timestamptz NOT NULL DEFAULT now()
);

CREATE TABLE IF NOT EXISTS tags (
    id bigserial PRIMARY KEY,
    name text NOT NULL CHECK (btrim(name) <> '')
);

CREATE UNIQUE INDEX IF NOT EXISTS idx_tags_name_lower ON tags (lower(name));

CREATE TABLE IF NOT EXISTS expense_tags (
    expense_id bigint NOT NULL REFERENCES expenses (id) ON DELETE CASCADE,
    tag_id bigint NOT NULL REFERENCES tags (id) ON DELETE CASCADE,
    PRIMARY KEY (expense_id, tag_id)
);

CREATE INDEX IF NOT EXISTS idx_expense_tags_tag_id ON expense_tags (tag_id);

CREATE OR REPLACE FUNCTION set_updated_at ()
    RETURNS TRIGGER
    AS $$
BEGIN
    NEW.updated_at = now();
    RETURN NEW;
END;
$$
LANGUAGE plpgsql;

CREATE TRIGGER expenses_set_updated_at
    BEFORE UPDATE ON expenses
    FOR EACH ROW
    EXECUTE FUNCTION set_updated_at ();

