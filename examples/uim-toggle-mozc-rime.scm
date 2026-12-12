;; Example ~/.uim: switch between Mozc (Japanese) and Rime (Chinese) with Ctrl+Q,
;; turn input on/off with Ctrl+J. Useful where Ctrl+Space is not available
;; (e.g. some mobile terminals).

(define-key generic-on-key? '("<Control>j" "<Control>J"))
(define-key generic-off-key? '("<Control>j" "<Control>J"))
(define-key mozc-on-key? '("<Control>j" "<Control>J"))
(define-key mozc-off-key? '("<Control>j" "<Control>J"))

(define enable-im-toggle? #t)
(define toggle-im-alt-im 'rime)
(define-key toggle-im-key? '("<Control>q" "<Control>Q"))

;; Turn Rime on right after switching to it.
(require-module "rime")
(define toggle-im-orig toggle-im)
(define toggle-im
  (lambda (uc c)
    (toggle-im-orig uc c)
    (let ((nc (im-retrieve-context uc)))
      (if (and nc (eq? (im-name (context-im nc)) 'rime))
          (rime-set-on! nc #t)))))

;; Optional: status line labels for uim-fep -s lastline
(register-action 'action_rime_off
                 (lambda (rc) (list 'off "英 ^J:中 ^Q:日" "English" "Direct input"))
                 (lambda (rc) (not (rime-context-on rc)))
                 (lambda (rc) (rime-set-on! rc #f)))
(register-action 'action_rime_on
                 (lambda (rc) (list 'on "中 ^J:英 ^Q:日" "中文" "Rime pinyin"))
                 (lambda (rc) (rime-context-on rc))
                 (lambda (rc) (rime-set-on! rc #t)))
